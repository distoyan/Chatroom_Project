#include <stdio.h>
#include <string.h>
#include "client_recv.h"

#define NB_HANDLERS 10
static void handle_OKAY(const char *line);
static void handle_ERR(const char *line);
static void handle_SENT(const char *line);
static void handle_PRIV(const char *line);
static void handle_JOIN(const char *line);
static void handle_EXIT(const char *line);
static void handle_TALK(const char *line);
static void handle_QUIT(const char *line);
static void handle_LIST(const char *line);
static void handle_MEMB(const char *line);

struct server_cmd{
    const char *name;
    void (*func)(const char *line);
};

static struct server_cmd server_cmds[NB_HANDLERS] = {
    { "OKAY", handle_OKAY },
    { "ERR!", handle_ERR },
    { "SENT", handle_SENT },
    { "PRIV", handle_PRIV },
    { "JOIN", handle_JOIN },    
    { "EXIT", handle_EXIT },
    { "TALK", handle_TALK },
    { "QUIT", handle_QUIT },
    { "LIST", handle_LIST },
    { "MEMB", handle_MEMB },
};

void find_handeler(const char *line){
    char cmd[16];

    sscanf(line, "%15s", cmd);
    for (int i = 0; i < NB_HANDLERS; i++){
        if (strcmp(cmd, server_cmds[i].name) == 0) {
            server_cmds[i].func(line);
            return;
        }
    }

    printf("   #%s\n", line);
}

static void handle_OKAY(const char *line){
    (void) line;

    printf("You are now identified.\n");
    printf("Commands:\n");
    printf("  /n <pseudo>               identify yourself\n");
    printf("  /l                        list public channels\n");
    printf("  /j <channel>              join a channel\n");
    printf("  /e <channel>              leave a channel\n");
    printf("  /p <pseudo> <message>     send a private message\n");
    printf("  /t <channel> <message>    talk in a channel\n");
    printf("  /s <channel>              change current channel\n");
    printf("  /c                        show joined channels\n");
    printf("  /q                        disconnect\n");
    printf("\nAfter /j, you can type a normal message and it will be sent to that channel.\n");
}

static const char *error_message(int code){
    switch (code) {
        case 0:  return "Server error";
        case 1:  return "Invalid command";
        case 2:  return "You must identify yourself first";
        case 3:  return "You are not a member of this channel";
        case 10: return "Invalid username";
        case 11: return "Name does not exist";
        case 12: return "This username is already taken";
        case 20: return "Invalid message";
        case 21: return "Message could not be delivered";
        default: return "Unknown error";
    }
}

static void handle_ERR(const char *line){
    int code;

    if (sscanf(line, "ERR! %d", &code) == 1){
        printf("%s. [%02d]\n", error_message(code), code);
    }
}

static void handle_SENT(const char *line){
    char pseudo[16];

    if (sscanf(line, "SENT %15s", pseudo) == 1){
        printf("[Private message sent to %s]\n", pseudo);
    }
}

static void handle_PRIV(const char *line){
    char pseudo[16];
    char message[1025];

    if (sscanf(line, "PRIV %15s %1024[^\n]", pseudo, message) == 2){
        printf("[%s -> you] %s\n", pseudo, message);
    }
}

static void handle_JOIN(const char *line){
    char pseudo[16];
    char channel[16];

    if (sscanf(line, "JOIN %15s %15s", pseudo, channel) == 2){
        printf("[%s joined #%s]\n", pseudo, channel);
    }
}

static void handle_EXIT(const char *line){
    char pseudo[16];
    char channel[16];

    int n = sscanf(line, "EXIT %15s %15s", pseudo, channel);

    if (n == 2){
        printf("[%s left #%s]\n", pseudo, channel);
    }
    if (n == 1){
        printf("[You left #%s]\n", pseudo);
    }
}

static void handle_TALK(const char *line){
    char channel[16];
    char pseudo[16];
    char message[1025];

    if (sscanf(line, "TALK %15s %15s %1024[^\n]", channel, pseudo, message) == 3){
        printf("[%s] %s: %s\n", channel, pseudo, message);
    }
}

static void handle_QUIT(const char *line){
    char pseudo[16];

    if (sscanf(line, "QUIT %15s", pseudo) == 1){
        printf("[%s disconnected]\n", pseudo);
    }
}

static void handle_LIST(const char *line){
    int count;

    if (sscanf(line, "LIST %d", &count) == 1){
        printf("Public channels (%d):\n", count);
    }
}

static void handle_MEMB(const char *line){
    char channel[16];
    int count;

    if (sscanf(line, "MEMB %15s %d", channel, &count) == 2){
        printf("Members of #%s (%d):\n", channel, count);
    }

}