CC= gcc
CFLAGS= -c -g -Wall -Wextra
LFLAGS = -Wall -Wextra
DEPS = fat8.h

default: all

all: test1 test2 test3 test4 test5 test6 test7 test8 test9 test10

test10: test10.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test10.o fat8.o -o test10

test10.o:
	$(CC) $(CFLAGS) test10.c -o test10.o

test9: test9.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test9.o fat8.o -o test9

test9.o:
	$(CC) $(CFLAGS) test9.c -o test9.o

test8: test8.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test8.o fat8.o -o test8

test8.o:
	$(CC) $(CFLAGS) test8.c -o test8.o

test7: test7.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test7.o fat8.o -o test7

test7.o:
	$(CC) $(CFLAGS) test7.c -o test7.o

test6: test6.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test6.o fat8.o -o test6

test6.o:
	$(CC) $(CFLAGS) test6.c -o test6.o

test5: test5.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test5.o fat8.o -o test5

test5.o:
	$(CC) $(CFLAGS) test5.c -o test5.o

test4: test4.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test4.o fat8.o -o test4

test4.o:
	$(CC) $(CFLAGS) test4.c -o test4.o

test3: test3.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test3.o fat8.o -o test3

test3.o:
	$(CC) $(CFLAGS) test3.c -o test3.o

test2: test2.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test2.o fat8.o -o test2

test2.o:
	$(CC) $(CFLAGS) test2.c -o test2.o

test1: test1.o fat8.o $(DEPS)
	$(CC) $(LFLAGS) test1.o fat8.o -o test1

fat8.o: fat8.c $(DEPS)
	$(CC) $(CFLAGS) fat8.c -o fat8.o

test1.o:
	$(CC) $(CFLAGS) test1.c -o test1.o

clean:
	rm -f *.o *.f8 *.hex test1 test2 test3 test4 test5 test6 test7 test8 test9 test10
	rm -f test10_temp.txt