#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <netdb.h>
#include <poll.h>
#include "tcp.h"
#include "client_recv.h"
#include "client_send.h"

#define BUF_SIZE 1024

int main(int argc, char *argv[]){
    int sock, numbytes;
    struct pollfd pfd[2];
    char buf[BUF_SIZE];

    if (argc != 3){
        fprintf(stderr, "Usage: %s [HOST] PORT\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    sock = tcp_connect(argv[1], argv[2]);
                        /*host et port*/
    printf("Connected to server.\n");
    printf("Please identify yourself with: /n <username>\n");
    printf("Type /h to see the available commands.\n");

    //boucle principale
    pfd[0].fd = sock;
    pfd[0].events = POLLIN;
    pfd[1].fd = STDIN_FILENO;
    pfd[1].events = POLLIN;
    
    for(;;){
        memset(&buf, 0, sizeof buf);
        if (poll(pfd, 2, -1) == -1){
            perror ("client: poll");
            exit(EXIT_FAILURE);
        }
        if (pfd[0].revents & POLLIN){
            numbytes = recv(sock, buf, BUF_SIZE-1, 0);
            if (numbytes == -1){
                perror("client: recv");
                close(sock);
                exit(EXIT_FAILURE);
            }
            if (numbytes == 0){
                fprintf(stderr, "client: server closed\n");
                close(sock);
                exit(EXIT_FAILURE);
            }
            buf[numbytes] = '\0';

            char *line = buf;
            char *next;

            while ((next = strchr(line, '\n')) != NULL){
                *next = '\0';
                if (*line != '\0'){
                    find_handeler(line);
                }
                line = next + 1;
            }
        }
        if (pfd[1].revents & POLLIN){
            if ((numbytes = read(STDIN_FILENO, buf, BUF_SIZE - 1)) == -1){
                perror("client: read");
                close(sock);
                exit(EXIT_FAILURE);
            }
            buf[numbytes] = '\0';

            char *line = buf;
            char *next;

            while ((next = strchr(line, '\n')) != NULL){
                *next = '\0';
                find_client_handeler(sock, line);
                line = next + 1;
            }
        }
    }
    close(sock);
    return 0;
}