// (2020113673, 최지훈)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <fcntl.h>

#define BUF_SIZE 100
#define SEQ_START 1000

typedef struct {
	int seq;
	int ack;
	int buf_len;
	char buf[BUF_SIZE+1];
}Packet;

void error_handling(char *message);

int main(int argc, char *argv[])
{
	int serv_sock;
	int clnt_sock;
	int fd;
	struct sockaddr_in serv_addr;
	struct sockaddr_in clnt_addr;
	socklen_t clnt_addr_size;
	Packet packet;
	ssize_t bytes_send, bytes_rcv;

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

	if(bind(serv_sock, (struct sockaddr*) &serv_addr, sizeof(serv_addr))==-1)
		error_handling("bind() error");

	if(listen(serv_sock, 5)==-1)
		error_handling("listen() error");

	clnt_addr_size = sizeof(clnt_addr);

	clnt_sock = accept(serv_sock, (struct sockaddr*)&clnt_addr, &clnt_addr_size);
	if(clnt_sock==-1)
		error_handling("accept() error");

	bytes_rcv = read(clnt_sock, &packet, sizeof(Packet));
	fd = open(packet.buf, O_RDONLY);
	if(fd == -1){
		printf("%s File Not Found\n", packet.buf);
		packet.seq = 0;
		packet.ack = 0;
		strcpy(packet.buf, "File Not Found");
		packet.buf_len = strlen(packet.buf);
		bytes_send = write(clnt_sock, &packet, sizeof(Packet));
	}
	else{
		printf("[Server] sending %s\n\n", packet.buf);
		packet.seq = SEQ_START;
		char file_name[BUF_SIZE+1];
		strcpy(file_name, packet.buf);
		int read_bytes;
		while(1)
		{
			read_bytes = read(fd, packet.buf, BUF_SIZE);
			if (read_bytes == 0){
				strcpy(packet.buf, "FIN");
				packet.buf_len = -1;
				bytes_send = write(clnt_sock, &packet, sizeof(Packet));
				break;
			}
			packet.buf_len = read_bytes;
			bytes_send = write(clnt_sock, &packet, sizeof(Packet));
			printf("[Server] Tx: SEQ: %d, %d byte data\n", packet.seq, packet.buf_len);
			bytes_rcv = read(clnt_sock, &packet, sizeof(Packet));
			printf("[Server] Rx ACK: %d\n\n", packet.ack);
			packet.seq = packet.ack;
		}	

		printf("%s sent (%d Bytes)\n", file_name, packet.seq - SEQ_START);
		close(fd);
	}

	printf("Exit server\n");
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

