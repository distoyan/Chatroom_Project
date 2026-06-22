#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include "client_send.h"

#define NB_HANDLERS 10
#define MAX_CHANNELS 32

static char current_channel[16] = "";
static char joined_channels[MAX_CHANNELS][16];
static int joined_count = 0;

static void handle_NAME(int sock, const char *line);
static void handle_LIST(int sock, const char *line);
static void handle_JOIN(int sock, const char *line);
static void handle_EXIT(int sock, const char *line);
static void handle_PRIV(int sock, const char *line);
static void handle_TALK(int sock, const char *line);
static void handle_QUIT(int sock, const char *line);
static void handle_HELP(int sock, const char *line);
static void handle_SWITCH(int sock, const char *line);
static void handle_CHANNELS(int sock, const char *line);

struct client_cmd {
    const char *name;
    void (*func)(int sock, const char *line);
};

static struct client_cmd client_cmds[NB_HANDLERS] = {
    { "/n", handle_NAME },
    { "/l", handle_LIST },
    { "/j", handle_JOIN },
    { "/e", handle_EXIT },
    { "/p", handle_PRIV },
    { "/t", handle_TALK },
    { "/q", handle_QUIT },
    { "/h", handle_HELP },
    { "/s", handle_SWITCH },
    { "/c", handle_CHANNELS },
};

static void send_line(int sock, const char *line){
    send(sock, line, strlen(line), 0);
}

void find_client_handeler(int sock, const char *line){
    char cmd[16];

    sscanf(line, "%15s", cmd);
    if (line[0] == '\0') {
        send_line(sock, "\n");
        return;
    }
    if (cmd[0] == '/'){
        for (int i = 0; i < NB_HANDLERS; i++){
            if (strcmp(cmd, client_cmds[i].name) == 0){
                client_cmds[i].func(sock, line);
                return;
            }
        }
        printf("Unknown command. Type /h.\n");
        return;
    }
    handle_TALK(sock, line);
}

static void handle_NAME(int sock, const char *line){
    char out[64];

        strcpy(out, "NAME");
        strcat(out, line + 2);
        strcat(out, "\n");
        send_line(sock, out);
}

static void handle_LIST(int sock, const char *line){
    (void) line;
    send_line(sock, "LIST\n");
}

static void handle_JOIN(int sock, const char *line){
    char channel[16];
    char out[64];

    strcpy(out, "JOIN");
    strcat(out, line + 2);
    strcat(out, "\n");
    send_line(sock, out);

    if (sscanf(line, "/j %15s", channel) == 1){

        if (strlen(channel) > 14){
            return;
        }
        int found = 0;
        for (int i = 0; i < joined_count; i++){
            if (strcmp(joined_channels[i], channel) == 0){
                found = 1;
                break;
            }
        }
        if (!found && joined_count < MAX_CHANNELS){
            strcpy(joined_channels[joined_count], channel);
            joined_count++;
        }
        strcpy(current_channel, channel);
    }
}

static void handle_EXIT(int sock, const char *line){
    char channel[16];
    char out[64];

    strcpy(out, "EXIT");
    strcat(out, line + 2);
    strcat(out, "\n");
    send_line(sock, out);
    if (sscanf(line, "/e %15s", channel) == 1){
        for (int i = 0; i < joined_count; i++){
            if (strcmp(joined_channels[i], channel) == 0){
                for (int j = i; j < joined_count - 1; j++){
                    strcpy(joined_channels[j], joined_channels[j + 1]);
                }
                joined_count--;
                break;
            }
        }
        if (strcmp(current_channel, channel) == 0){
            current_channel[0] = '\0';
        }
    }
}

static void handle_PRIV(int sock, const char *line){
    char out[1100];

    strcpy(out, "PRIV");
    strcat(out, line + 2);
    strcat(out, "\n");
    send_line(sock, out);
}

static void handle_TALK(int sock, const char *line){
    char out[1100];

    if (strncmp(line, "/t ", 3) == 0){
        strcpy(out, "TALK");
        strcat(out, line + 2);
        strcat(out, "\n");
        send_line(sock, out);
        return;
    }
    strcpy(out, "TALK ");
    strcat(out, current_channel);
    strcat(out, " ");
    strcat(out, line);
    strcat(out, "\n");
    send_line(sock, out);
}

static void handle_QUIT(int sock, const char *line){
    (void) line;
    send_line(sock, "QUIT\n");
}

//client ui helpers

static void handle_HELP(int sock, const char *line){
    (void) sock;
    (void) line;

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

static void handle_SWITCH(int sock, const char *line){
    (void) sock;
    char channel[16];

    if (sscanf(line, "/s %15s", channel) != 1){
        printf("Usage: /s <channel>\n");
        return;
    }
    for (int i = 0; i < joined_count; i++){
        if (strcmp(joined_channels[i], channel) == 0){
            strcpy(current_channel, channel);
            printf("Current channel: #%s\n", current_channel);
            return;
        }
    }
    printf("You have not joined #%s. Use /j %s to join/create it.\n", channel, channel);
}

static void handle_CHANNELS(int sock, const char *line){
    (void) sock;
    (void) line;

    if (joined_count == 0){
        printf("You have not joined any channels.\n");
        return;
    }
    printf("Joined channels:\n");
    for (int i = 0; i < joined_count; i++){
        if (strcmp(joined_channels[i], current_channel) == 0)
            printf("  * #%s\n", joined_channels[i]);
        else
            printf("    #%s\n", joined_channels[i]);
    }
}
