CC = gcc
CFLAGS = -Wall -pedantic -std=c99
LDLIBS = -lrt -lpthread -lm

HEADERS = $(wildcard src/*.h src/utils/*.h)

all: solve src/slave src/view

solve: src/application.o src/utils/utils.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

src/slave: src/slave.o src/utils/utils.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

src/view: src/view.o src/utils/utils.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o src/utils/*.o solve src/slave src/view solve_output.txt
	rm -f /tmp/tp1SlavePipe* /dev/shm/sem.tp1SlaveSem* /dev/shm/sem.tp1ViewSem* /dev/shm/tp1View*

test: all
	sh test.sh

install:
	apt-get install minisat

.PHONY: all clean test install
