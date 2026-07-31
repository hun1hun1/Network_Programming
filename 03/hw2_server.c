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

int main(int argc, char *argv[])
{
	int serv_sock;
	int clnt_sock;	

	char *str_ptr;
	int r_size;
	int w_size;
	struct sockaddr_in serv_addr;
	struct sockaddr_in clnt_addr;
	socklen_t clnt_addr_size;

	char message[]="Hello World!";
	if(argc!=2){
		printf("Usage : %s <port>\n", argv[0]);
		exit(1);
	}
	serv_sock = socket(PF_INET, SOCK_STREAM, 0);
	if(serv_sock == -1)
		error_handling("socket() error");

	memset(&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family=AF_INET;
	serv_addr.sin_addr.s_addr=htonl(INADDR_ANY);
	serv_addr.sin_port=htons(atoi(argv[1]));

	if(bind(serv_sock, (struct sockaddr*) &serv_addr, sizeof(serv_addr)) == -1)
		error_handling("bind() error");

	if(listen(serv_sock, 5) == -1)
		error_handling("listen() error");

	clnt_addr_size=sizeof(clnt_addr);
	clnt_sock=accept(serv_sock, (struct sockaddr*)&clnt_addr, &clnt_addr_size);

	if(clnt_sock==-1)
		error_handling("accept() error");
	
	while(1)
	{
		r_size = read(clnt_sock, rcv_msg, sizeof(rcv_msg));
		if(strcmp(rcv_msg, "quit") == 0)
		{
			printf("quit received and exit program!\n");
			break;
		}
		printf("[Rx] Received Dotted-Decimal Address: %s\n", rcv_msg);
		if(!inet_aton(rcv_msg, &clnt_addr.sin_addr))
		{
			strcpy(send_msg, "Address conversion fail: Format error.");
			w_size = write(clnt_sock, send_msg, sizeof(send_msg));
			printf("[Tx] %s\n\n", send_msg);
		}
		else
		{
			printf("inet_aton: %s -> %#x\n", rcv_msg, clnt_addr.sin_addr.s_addr);
			str_ptr = inet_ntoa(clnt_addr.sin_addr);
			printf("inet_ntoa: %#x -> %s\n", clnt_addr.sin_addr.s_addr, str_ptr);
			strcpy(send_msg, "Address conversion success");
			w_size = write(clnt_sock, send_msg, sizeof(send_msg));
			printf("[Tx] %s\n\n", send_msg);
		}
	}

	close(clnt_sock);
	close(serv_sock);
	return 0;
}

void error_handling(char *message)
{
	fputs(message, stderr);
	fputc('\n', stderr);
	exit(1);
}

