CC=gcc
CFLAGS=-Wall -Wextra -std=gnu11

client: client.o tcp.o client_recv.o client_send.o
	$(CC) $(CFLAGS) -o client client.o tcp.o client_recv.o client_send.o

client.o: client.c tcp.h client_recv.h client_send.h
tcp.o: tcp.c tcp.h
client_recv.o: client_recv.c client_recv.h
client_send.o: client_send.c client_send.h

clean:
	rm -f *.o client