/*
 * net.c - Playing over the network (Sprint 3), see net.h.
 */
#define _DEFAULT_SOURCE   /* for getifaddrs and inet_ntop with -std=c99 */

#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <ifaddrs.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "net.h"

#define LINE_SIZE 64

void printMyAddresses(void) {
    struct ifaddrs *list, *it;
    char ip[INET_ADDRSTRLEN];

    if (getifaddrs(&list) != 0) {
        return;
    }
    printf("Your IP address:");
    for (it = list; it != NULL; it = it->ifa_next) {
        if (it->ifa_addr == NULL || it->ifa_addr->sa_family != AF_INET) {
            continue;
        }
        inet_ntop(AF_INET, &((struct sockaddr_in *) it->ifa_addr)->sin_addr,
                  ip, sizeof ip);
        if (strcmp(ip, "127.0.0.1") != 0) {
            printf(" %s", ip);
        }
    }
    printf("\n");
    freeifaddrs(list);
}

/* Adds a received move to the queue and wakes up the main thread. */
static void pushMove(Connection *conn, Move move) {
    pthread_mutex_lock(&conn->lock);
    if (conn->count < NET_QUEUE_SIZE) {
        conn->queue[(conn->head + conn->count) % NET_QUEUE_SIZE] = move;
        conn->count++;
    }
    pthread_cond_signal(&conn->moveArrived);
    pthread_mutex_unlock(&conn->lock);
}

/*
 * The receiver thread. recv can return part of a line or several lines at
 * once, so the bytes are collected in line[] until a '\n' is found.
 * It stops when the other player closes the connection.
 */
static void *receiveLoop(void *arg) {
    Connection *conn = arg;
    char line[LINE_SIZE];
    int length = 0;
    char ch;

    while (recv(conn->sock, &ch, 1, 0) == 1) {
        if (ch != '\n') {
            if (length < LINE_SIZE - 1) {
                line[length++] = ch;
            }
            continue;
        }
        line[length] = '\0';
        length = 0;

        Move move;
        if (sscanf(line, "MOVE %d %d %d %d", &move.row1, &move.col1,
                   &move.row2, &move.col2) == 4) {
            pushMove(conn, move);
        }
    }

    pthread_mutex_lock(&conn->lock);
    conn->closed = 1;
    pthread_cond_signal(&conn->moveArrived);
    pthread_mutex_unlock(&conn->lock);
    return NULL;
}

/* Sets up the queue and starts the receiver thread on a connected socket. */
static int startReceiver(Connection *conn, int sock) {
    conn->sock = sock;
    conn->head = 0;
    conn->count = 0;
    conn->closed = 0;
    pthread_mutex_init(&conn->lock, NULL);
    pthread_cond_init(&conn->moveArrived, NULL);

    /* If the other player quits, writing to the socket must not kill the game. */
    signal(SIGPIPE, SIG_IGN);

    if (pthread_create(&conn->receiver, NULL, receiveLoop, conn) != 0) {
        printf("Could not start the receiver thread.\n");
        pthread_mutex_destroy(&conn->lock);
        pthread_cond_destroy(&conn->moveArrived);
        close(sock);
        return -1;
    }
    return 0;
}

int netHost(Connection *conn, int port) {
    struct sockaddr_in addr, peer;
    socklen_t peerSize = sizeof peer;
    int listener, sock, yes = 1;
    char ip[INET_ADDRSTRLEN];

    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        return -1;
    }
    /* Lets us host again right away after a game ends. */
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(listener, (struct sockaddr *) &addr, sizeof addr) < 0
            || listen(listener, 1) < 0) {
        perror("bind/listen");
        close(listener);
        return -1;
    }

    printMyAddresses();
    printf("Waiting for the other player to join on port %d...\n", port);
    fflush(stdout);

    sock = accept(listener, (struct sockaddr *) &peer, &peerSize);
    close(listener);   /* only one player can join */
    if (sock < 0) {
        perror("accept");
        return -1;
    }
    inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof ip);
    printf("Player B joined from %s.\n", ip);
    return startReceiver(conn, sock);
}

int netJoin(Connection *conn, const char *ip, int port) {
    struct sockaddr_in addr;
    int sock;

    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        printf("\"%s\" is not a valid IP address.\n", ip);
        return -1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return -1;
    }
    if (connect(sock, (struct sockaddr *) &addr, sizeof addr) < 0) {
        printf("Could not connect to %s on port %d. Is the other player hosting?\n",
               ip, port);
        close(sock);
        return -1;
    }
    return startReceiver(conn, sock);
}

int netSendMove(Connection *conn, Move move) {
    char line[LINE_SIZE];
    int length = snprintf(line, sizeof line, "MOVE %d %d %d %d\n",
                          move.row1, move.col1, move.row2, move.col2);
    int sent = 0;

    while (sent < length) {
        ssize_t n = send(conn->sock, line + sent, length - sent, 0);
        if (n <= 0) {
            return -1;
        }
        sent += n;
    }
    return 0;
}

int netReceiveMove(Connection *conn, Move *move) {
    int result = -1;

    pthread_mutex_lock(&conn->lock);
    /* A while loop, not an if: the wait can wake up with nothing new. */
    while (conn->count == 0 && !conn->closed) {
        pthread_cond_wait(&conn->moveArrived, &conn->lock);
    }
    if (conn->count > 0) {
        *move = conn->queue[conn->head];
        conn->head = (conn->head + 1) % NET_QUEUE_SIZE;
        conn->count--;
        result = 0;
    }
    pthread_mutex_unlock(&conn->lock);
    return result;
}

void netClose(Connection *conn) {
    /* shutdown makes the receiver's recv return, so the thread can finish. */
    shutdown(conn->sock, SHUT_RDWR);
    pthread_join(conn->receiver, NULL);
    close(conn->sock);
    pthread_mutex_destroy(&conn->lock);
    pthread_cond_destroy(&conn->moveArrived);
}
