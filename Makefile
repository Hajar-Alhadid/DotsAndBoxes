CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -pthread
TARGET = dotsandboxes
OBJS = main.o board.o game.o input.o lines.o chains.o bot.o net.o
SIM = simulate
SIM_OBJS = simulate.o board.o game.o lines.o chains.o bot.o

all: $(TARGET) $(SIM)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(SIM): $(SIM_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

main.o: main.c board.h game.h input.h bot.h net.h
	$(CC) $(CFLAGS) -c main.c

board.o: board.c board.h
	$(CC) $(CFLAGS) -c board.c

game.o: game.c game.h board.h
	$(CC) $(CFLAGS) -c game.c

input.o: input.c input.h game.h board.h
	$(CC) $(CFLAGS) -c input.c

lines.o: lines.c lines.h board.h game.h
	$(CC) $(CFLAGS) -c lines.c

chains.o: chains.c chains.h lines.h board.h game.h
	$(CC) $(CFLAGS) -c chains.c

bot.o: bot.c bot.h lines.h chains.h board.h game.h
	$(CC) $(CFLAGS) -c bot.c

net.o: net.c net.h game.h board.h
	$(CC) $(CFLAGS) -c net.c

simulate.o: simulate.c bot.h lines.h board.h game.h
	$(CC) $(CFLAGS) -c simulate.c

run: $(TARGET)
	./$(TARGET)

# Plays many automatic games to test the bot (see simulate.c).
test: $(SIM)
	./$(SIM) 200

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TARGET)

valgrind-test: $(SIM)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(SIM) 5 1

# Plays a whole network game on this machine: the host and the player who
# joins run at the same time and talk over 127.0.0.1.
net-test: $(TARGET)
	./$(TARGET) < tests/net_host.txt > net_host.log &
	sleep 1
	./$(TARGET) < tests/net_join.txt > net_join.log
	sleep 1
	tail -6 net_host.log
	tail -6 net_join.log

clean:
	rm -f $(OBJS) $(SIM_OBJS) $(TARGET) $(SIM) net_host.log net_join.log

.PHONY: all run test valgrind valgrind-test net-test clean
