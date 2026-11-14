CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
TARGET = dotsandboxes
OBJS = main.o board.o game.o input.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

main.o: main.c board.h game.h input.h
	$(CC) $(CFLAGS) -c main.c

board.o: board.c board.h
	$(CC) $(CFLAGS) -c board.c

game.o: game.c game.h board.h
	$(CC) $(CFLAGS) -c game.c

input.o: input.c input.h game.h board.h
	$(CC) $(CFLAGS) -c input.c

run: $(TARGET)
	./$(TARGET)

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: run valgrind clean
