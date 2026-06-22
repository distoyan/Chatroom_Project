#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <netdb.h>
#include "tcp.h"

int tcp_connect(const char *host, const char *port){
    int status;
    struct addrinfo hints, *res;
    struct addrinfo *servinfo; // will point to the results
    int sock;
    

    memset(&hints, 0, sizeof hints); // make sure the struct is empty
    hints.ai_family = AF_UNSPEC;     // don't care IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM; // TCP stream sockets

    if ((status = getaddrinfo(host, port, &hints, &servinfo)) != 0){
        fprintf(stderr, "client gai error: %s\n", gai_strerror(status));
        exit(EXIT_FAILURE);
    }


    // make a socket:
    for(res = servinfo; res != NULL; res = res->ai_next){
        if ((sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol)) == -1){
            perror("client: socket");
            continue;
        }
        //connect
        if (connect(sock, res->ai_addr, res->ai_addrlen) == -1){
            close(sock);
            continue;
        }
        break;
    }
    freeaddrinfo(servinfo); // free the linked-list

    if (res == NULL){
        fprintf(stderr, "client: failed to connect\n");
        exit(1);
    }

    return sock;
}