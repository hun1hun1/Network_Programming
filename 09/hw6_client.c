// (2020113673, 최지훈)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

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

int main(int argc, char *argv[])
{
	int sock;
	int pac_sz = 0;
	PACKET ping_pac, pong_pac;
	int rand_sec = 0;
	time_t now;
	struct sockaddr_in serv_adr;
    srand(time(NULL));

	if(argc!=3) {
		printf("Usage : %s <IP> <port>\n", argv[0]);
		exit(1);
	}

	sock=socket(PF_INET, SOCK_STREAM, 0);
	if(sock==-1)
		error_handling("socket() error");

	memset(&serv_adr, 0, sizeof(serv_adr));
	serv_adr.sin_family=AF_INET;
	serv_adr.sin_addr.s_addr=inet_addr(argv[1]);
	serv_adr.sin_port=htons(atoi(argv[2]));

	if(connect(sock, (struct sockaddr*)&serv_adr, sizeof(serv_adr))==-1)
		error_handling("connect() error!");
	else
		puts("Connected............");

	int count = 1;
	rand_sec = rand() % 5 + 1;
	ping_pac.cmd = PING_MSG;
	sleep(rand_sec);
	now = time(NULL);
	struct tm *p;
	p = localtime(&now);
	sprintf(ping_pac.time_msg, "%d:%d:%d", p->tm_hour, p->tm_min, p->tm_sec);
	pac_sz = write(sock, &ping_pac, sizeof(PACKET));
	printf("[Tx] PING(%d), sleep(%d), [%2d]: %s => ", ping_pac.cmd, rand_sec, count++, ping_pac.time_msg);
	pac_sz = read(sock, &pong_pac, sizeof(PACKET));
	for (int i = 0; i < 9; i++)
	{
		if (pong_pac.cmd == PONG_MSG)
		{
			printf("[Rx] PONG(%d), time: %s\n", pong_pac.cmd, pong_pac.time_msg);
			ping_pac.cmd = PING_MSG;
			rand_sec = rand() % 5 + 1;
			sleep(rand_sec);
			now = time(NULL);
			p = localtime(&now);
			sprintf(ping_pac.time_msg, "%d:%d:%d", p->tm_hour, p->tm_min, p->tm_sec);
			pac_sz = write(sock, &ping_pac, sizeof(PACKET));
			printf("[Tx] PING(%d), sleep(%d), [%2d]: %s => ", ping_pac.cmd, rand_sec, count++, ping_pac.time_msg);
			pac_sz = read(sock, &pong_pac, sizeof(PACKET));
            if (i == 8)
            {
                printf("[Rx] PONG(%d), time: %s\n", pong_pac.cmd, pong_pac.time_msg);
            }
		}
		else if (pong_pac.cmd == TERMINATE_MSG)
		{
			printf("[Rx] TERMINATE(%d), Connection close\n", pong_pac.cmd);
			break;
		}
        else
        {
            printf("Not valid cmd...\n");
        }
	}
	
	printf("Client close\n");
	close(sock);
	return 0;
}

void error_handling(char *message)
{
	fputs(message, stderr);
	fputc('\n', stderr);
	exit(1);
}

