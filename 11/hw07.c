#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include <netinet/in.h>

#define TTL 64
#define BUF_SIZE 100
void error_handling(char *message);
void term_handler(int signo);
int recv_sock;
struct ip_mreq join_adr;

int main(int argc, char *argv[])
{
    int send_sock;
    struct sockaddr_in mul_adr, adr;
    pid_t pid;
    struct sigaction act;
    int time_live = TTL;
    int reuse = 1;
    int str_len;
    char buf[BUF_SIZE];
    char send_msg[150] = "\0";
    char recv_msg[150] = "\0";
    char name[20];
    time_t send_time;
    struct tm *p;

    if (argc != 4)
    {
        printf("Usage: %s <GroupIP> <PORT> <Name>\n", argv[0]);
        exit(1);
    }
    
    strncpy(name, argv[3], sizeof(name) - 1);
    name[19] = '\0';

    pid = fork();

    if (pid == 0)
    {
        act.sa_handler = term_handler;
        sigemptyset(&act.sa_mask);
        act.sa_flags = 0;
        sigaction(SIGTERM, &act, 0);

        recv_sock = socket(PF_INET, SOCK_DGRAM, 0);
        if (setsockopt(recv_sock, SOL_SOCKET, SO_REUSEADDR, (void*)&reuse, sizeof(reuse)) < 0)
        {
            error_handling("reuse error");
        }
        memset(&adr, 0, sizeof(adr));
        adr.sin_family = AF_INET;
        adr.sin_addr.s_addr = htonl(INADDR_ANY);
        adr.sin_port = htons(atoi(argv[2]));

        if (bind(recv_sock, (struct sockaddr*)&adr, sizeof(adr)) == -1)
            error_handling("bind() error");

        join_adr.imr_multiaddr.s_addr = inet_addr(argv[1]);
        join_adr.imr_interface.s_addr = htonl(INADDR_ANY);

        if (setsockopt(recv_sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, (void*)&join_adr, sizeof(join_adr)) < 0)
            error_handling("setsockopt() IP_ADD_MEMBERSHIP error");
        while(1)
        {
            str_len = recvfrom(recv_sock, recv_msg, 149, 0, NULL, 0);
            recv_msg[str_len] = '\0';
            printf("%s", recv_msg);
        }
    }
    else
    {
        send_sock = socket(PF_INET, SOCK_DGRAM, 0);
        memset(&mul_adr, 0, sizeof(mul_adr));
        mul_adr.sin_family = AF_INET;
        mul_adr.sin_addr.s_addr = inet_addr(argv[1]);
        mul_adr.sin_port = htons(atoi(argv[2]));

        setsockopt(send_sock, IPPROTO_IP, IP_MULTICAST_TTL, (void*)&time_live, sizeof(time_live));
        while(1)
        {
            fgets(buf, BUF_SIZE, stdin);
            if (strcmp(buf, "q\n") == 0 || strcmp(buf, "Q\n") == 0)
            {
                printf("SIGTERM: Multicast Receiver terminate!\n");
                kill(pid, SIGTERM);
                close(send_sock);
                printf("[Parent] send_sock closed\n");
                wait(NULL);
                break;
            }
            send_time = time(NULL);
            p = localtime(&send_time);
            sprintf(send_msg, "%d:%d:%d [%s] %s", p->tm_hour, p->tm_min, p->tm_sec, name, buf);
            sendto(send_sock, send_msg, strlen(send_msg), 0, (struct sockaddr*)&mul_adr, sizeof(mul_adr));
        }   
    }
    
    return 0;
}

void error_handling(char *message)
{
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(1);
}

void term_handler(int signo)
{
    setsockopt(recv_sock, IPPROTO_IP, IP_DROP_MEMBERSHIP, &join_adr, sizeof(join_adr));
    printf("Multicast drop membership and Exit\n");
    close(recv_sock);
    printf("[Child] recv_sock closed\n");
    exit(0);
}
