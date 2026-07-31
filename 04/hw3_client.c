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

typedef struct{
	int seq;
	int ack;
	int buf_len;
	char buf[BUF_SIZE+1];
}Packet;

void error_handling(char *message);

int main(int argc, char* argv[])
{
	int sock;
	struct sockaddr_in serv_addr;
	int fd;
	Packet packet;
	ssize_t bytes_send, bytes_rcv;

	if(argc!=3){
		printf("Usage : %s <IP> <port>\n", argv[0]);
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

	char file_name[BUF_SIZE+1];
	printf("\nInput file name: ");
	scanf("%s", packet.buf);
	getchar();
	strcpy(file_name, packet.buf);
	printf("[Client] request %s\n\n", packet.buf);
	packet.seq = 0;
	packet.ack = 0;
	packet.buf_len = strlen(packet.buf);
	bytes_send = write(sock, &packet, sizeof(Packet));
	
	bytes_rcv = read(sock, &packet, sizeof(Packet));
	if(strcmp(packet.buf, "File Not Found") == 0){
		printf("%s\n", packet.buf);
	}
	else{
		int write_byte;
		fd = open(file_name, O_WRONLY | O_CREAT, 0644);
		printf("[Client] Rx SEQ: %d, len: %d bytes\n", packet.seq, packet.buf_len);
		packet.ack = packet.seq + packet.buf_len;
		write_byte = write(fd, packet.buf, packet.buf_len);
		bytes_send = write(sock, &packet, sizeof(Packet));
		printf("[Client] Tx ACK: %d\n\n", packet.ack);
		while(1){
			bytes_rcv = read(sock, &packet, sizeof(Packet));
			if(strcmp(packet.buf, "FIN") == 0 && packet.buf_len == -1) break;
			printf("[Client] Rx SEQ: %d, len: %d bytes\n", packet.seq, packet.buf_len);
			packet.ack = packet.seq + packet.buf_len;
			write_byte = write(fd, packet.buf, packet.buf_len);
			bytes_send = write(sock, &packet, sizeof(Packet));
			printf("[Client] Tx ACK: %d\n\n", packet.ack);
		}
		printf("%s received (%d Bytes)\n", file_name, packet.seq - SEQ_START);
		close(fd);
	}
	printf("Exit client\n");
	close(sock);
	return 0;
}

void error_handling(char *message)
{
	fputs(message, stderr);
	fputc('\n', stderr);
	exit(1);
}

