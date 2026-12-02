/*
 * net.h - Playing over the network (Sprint 3).
 *
 * One player hosts the game and the other one joins it with the host's
 * IP address. After that they send each move to each other as one line
 * of text: "MOVE r1 c1 r2 c2".
 *
 * A second thread (the receiver) keeps reading from the socket and puts
 * every move it gets in a small queue. The main thread takes the moves
 * out of the queue when it is the other player's turn. Both threads use
 * the queue, so it is protected by a mutex, and a condition variable
 * wakes up the main thread when a move arrives.
 */
#ifndef NET_H
#define NET_H

#include <pthread.h>
#include "game.h"

#define NET_PORT 5050
#define NET_QUEUE_SIZE 64   /* more than the 49 lines on the board */

typedef struct {
    int sock;                    /* the connected socket */
    pthread_t receiver;          /* the thread that reads from sock */
    pthread_mutex_t lock;        /* protects everything below */
    pthread_cond_t moveArrived;  /* signaled when a move is added or closed is set */
    Move queue[NET_QUEUE_SIZE];  /* moves received but not used yet */
    int head;                    /* index of the oldest move in the queue */
    int count;                   /* number of moves in the queue */
    int closed;                  /* 1 once the other player has left */
} Connection;

/* Prints this machine's IP addresses so the other player knows what to type. */
void printMyAddresses(void);

/* Waits for the other player to connect on the given port.
   Returns 0 when connected, -1 on error. */
int netHost(Connection *conn, int port);

/* Connects to a game hosted at ip:port.
   Returns 0 when connected, -1 if it could not connect. */
int netJoin(Connection *conn, const char *ip, int port);

/* Sends one move to the other player. Returns 0 on success, -1 on error. */
int netSendMove(Connection *conn, Move move);

/* Waits until the other player's next move arrives.
   Returns 0 with the move, or -1 if the other player left. */
int netReceiveMove(Connection *conn, Move *move);

/* Closes the connection and waits for the receiver thread to finish. */
void netClose(Connection *conn);

#endif
