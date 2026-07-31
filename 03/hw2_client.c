// (2020113673, 최지훈)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#define BUF_SIZE 1024

char rcv_msg[BUF_SIZE];
char send_msg[BUF_SIZE];

void error_handling(char *message);

int main(int argc, char* argv[])
{
	int sock;
	struct sockaddr_in serv_addr;

	int r_size;
	int w_size;
	if(argc!=3){
		printf("Usage : %s <IP> <port> \n", argv[0]);
		exit(1);
	}

	sock = socket(PF_INET, SOCK_STREAM, 0);
	if(sock == -1)
		error_handling("socket() error");

	memset(&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family=AF_INET;
	serv_addr.sin_addr.s_addr=inet_addr(argv[1]);
	serv_addr.sin_port=htons(atoi(argv[2]));

	if(connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr))==-1)
		error_handling("connect() error!");

	while(1)
	{
		printf("\nInput dotted-decimal address: ");
		scanf("%s", send_msg);
		getchar();
		
		w_size = write(sock, send_msg, sizeof(send_msg));

		if(strcmp(send_msg, "quit") == 0)
		{
			printf("quit!\n");
			break;
		}
		r_size = read(sock, rcv_msg, sizeof(rcv_msg));
		printf("[Rx] %s\n", rcv_msg);
	}

	close(sock);
	return 0;
}

void error_handling(char *message)
{
	fputs(message, stderr);
	fputc('\n', stderr);
	exit(1);
}

