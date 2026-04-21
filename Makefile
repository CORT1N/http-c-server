CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
LDFLAGS = -pthread

TARGET = http_c_server

SRC = main.c src/config.c src/http.c src/worker.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

main.o: main.c include/config.h include/worker.h
	$(CC) $(CFLAGS) -c main.c -o main.o

src/config.o: src/config.c include/config.h
	$(CC) $(CFLAGS) -c src/config.c -o src/config.o

src/http.o: src/http.c include/config.h include/http.h
	$(CC) $(CFLAGS) -c src/http.c -o src/http.o

src/worker.o: src/worker.c include/config.h include/http.h include/worker.h
	$(CC) $(CFLAGS) -c src/worker.c -o src/worker.o

clean:
	rm -f $(TARGET) $(OBJ)

re: clean all

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean re run
