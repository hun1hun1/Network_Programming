// (2020113673, 최지훈)
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#define BUF_SIZE 100
#define PING_MSG 1
#define PONG_MSG 2
#define TERMINATE_MSG 3

typedef struct
{
    int cmd;
    char time_msg[BUF_SIZE];
} PACKET;

void error_handling(char *message);
void read_childproc(int sig);

int main(int argc, char *argv[])
{
    int serv_sock, clnt_sock;
    struct sockaddr_in serv_adr, clnt_adr;
    pid_t pid;
    struct sigaction act;
    socklen_t adr_sz;
    int pac_sz = 0, state = 0;
    int first = 1;
    PACKET ping_pac, pong_pac;
    time_t start, end;

    if(argc != 2)
    {
        printf("Usage: %s <port>\n", argv[0]);
        exit(1);
    }

    act.sa_handler = read_childproc;
    sigemptyset(&act.sa_mask);
    act.sa_flags=0;
    state = sigaction(SIGCHLD, &act, 0);

    serv_sock = socket(PF_INET, SOCK_STREAM, 0);
    memset(&serv_adr, 0, sizeof(serv_adr));
    serv_adr.sin_family=AF_INET;
    serv_adr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_adr.sin_port=htons(atoi(argv[1]));

    if(bind(serv_sock, (struct sockaddr*)&serv_adr, sizeof(serv_adr)) == - 1)
        error_handling("bind() error");

    if(listen(serv_sock, 5) == -1)
        error_handling("listen() error");

    clnt_sock = 0;

    while(1)
    {
        adr_sz = sizeof(clnt_adr);
        clnt_sock = accept(serv_sock, (struct sockaddr*)&clnt_adr, &adr_sz);
        if(clnt_sock == -1)
            continue;
        else
            printf("new client connected: %d\n", clnt_sock);
        pid = fork();
        if(pid == -1)
        {
            close(clnt_sock);
            continue;
        }
        if(pid == 0)
        {
            int termi = 0;
            close(serv_sock);
            while(1)
            {
                pac_sz = read(clnt_sock, &ping_pac, sizeof(PACKET));
                if(ping_pac.cmd == PING_MSG)
                {
                    if (first == 1)
                    {
                        start = time(NULL);
                        printf("[Rx] PING(%d) time: %s from Port(%d)=> ", ping_pac.cmd, ping_pac.time_msg, ntohs(clnt_adr.sin_port));
                        first = 0;
                        struct tm *p;
                        p = localtime(&start);
                        pong_pac.cmd = PONG_MSG;
                        sprintf(pong_pac.time_msg, "%d:%d:%d", p->tm_hour, p->tm_min, p->tm_sec);
                        pac_sz = write(clnt_sock, &pong_pac, sizeof(PACKET));
                        printf("[Tx] PONG(%d) %s to Port(%d)\n", pong_pac.cmd, pong_pac.time_msg, ntohs(clnt_adr.sin_port));
                    }
                    else
                    {
                        end = time(NULL);
                        if (difftime(end, start) > 4)
                            termi = 1;
                        struct tm *p;
                        p = localtime(&end);
                        sprintf(pong_pac.time_msg, "%d:%d:%d", p->tm_hour, p->tm_min, p->tm_sec);
                        printf("[Rx] PING(%d) time: %s from port(%d)=> ", ping_pac.cmd, ping_pac.time_msg, ntohs(clnt_adr.sin_port));
                        if (termi == 1)
                        {
                            pong_pac.cmd = TERMINATE_MSG;
                            pac_sz = write(clnt_sock, &pong_pac, sizeof(PACKET));
                            printf("[Tx] TERMINATE(%d): %s to Port(%d)\n", pong_pac.cmd, pong_pac.time_msg, ntohs(clnt_adr.sin_port));
                            break;
                        }
                        else
                        {
                            start = end;
                            pong_pac.cmd = PONG_MSG;
                            pac_sz = write(clnt_sock, &pong_pac, sizeof(PACKET));
                            printf("[Tx] PONG(%d) %s to Port(%d)\n", pong_pac.cmd, pong_pac.time_msg, ntohs(clnt_adr.sin_port));
                        }
                    }
                }
                else
                {
                    printf("Not valid cmd...\n");
                }
            }
            close(clnt_sock);
            puts("client disconnected...");
            return 0;
        }
        else
        {
            close(clnt_sock);
        }
    }
    close(serv_sock);
    return 0;
}

void read_childproc(int sig)
{
    pid_t pid;
    int status;
    pid = waitpid(-1, &status, WNOHANG);
    printf("remove proc id: %d\n", pid);
}

void error_handling(char *message)
{
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(1);
}

