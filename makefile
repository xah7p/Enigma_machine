CC=gcc
CFLAGS=-Wall -g -O2 -std=c99 -pthread
TARGETS=rotor1 rotor2 reflector client

all: $(TARGETS)

rotor1: rotor1.c
	$(CC) $(CFLAGS) rotor1.c -o rotor1.exe

rotor2: rotor2.c
	$(CC) $(CFLAGS) rotor2.c -o rotor2.exe

reflector: reflector.c
	$(CC) $(CFLAGS) reflector.c -o reflector.exe

client: client.c
	$(CC) $(CFLAGS) client.c -o client.exe

clean:
	rm -f $(TARGETS) *.o *.exe

.PHONY: all clean
