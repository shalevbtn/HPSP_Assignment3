CC = gcc
CPPFLAGS += -D_XOPEN_SOURCE=700
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
PARFLAGS = -pthread -fopenmp

.PHONY: all test clean
all: life
life: main.c simulation.c life.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(PARFLAGS) main.c simulation.c -o $@
test: life
	./life test
clean:
	rm -f life
