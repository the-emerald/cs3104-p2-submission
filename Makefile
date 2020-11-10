CC= gcc
CFLAGS= -c -g -Wall -Wextra
LFLAGS = -Wall -Wextra
DEPS = fat8.h

default: all

all: test1

test1: test1.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test1.o fat8.o -o test1

fat8.o: fat8.c $(DEPS)
	$(CC) $(CFLAGS) fat8.c -o fat8.o

test1.o:
	$(CC) $(CFLAGS) tests/test1.c -o test1.o

clean:
	rm -f test1 *.o