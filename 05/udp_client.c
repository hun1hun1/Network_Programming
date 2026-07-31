// (2020113673, 최지훈)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#define BOARD_SIZE 5

#define GAME_REQ 1
#define GAME_RES 2
#define GAME_END 3

typedef struct
{
    int cmd;
    char ch;
} REQ_PACKET;

typedef struct
{
    int cmd;
    char board[BOARD_SIZE][BOARD_SIZE];
    int result;
} RES_PACKET;

void error_handling(char *message);

int main(int argc, char *argv[])
{
	int sock;
    REQ_PACKET reqpac;
    RES_PACKET respac;
    int respac_sz;
	socklen_t adr_sz;
	struct sockaddr_in serv_adr, from_adr;

	if(argc!=3){
		printf("Usage : %s <IP> <port>\n", argv[0]);
		exit(1);
	}
	sock=socket(PF_INET, SOCK_DGRAM, 0);
	if(sock==-1)
		error_handling("socket() error");

	memset(&serv_adr, 0, sizeof(serv_adr));
	serv_adr.sin_family=AF_INET;
	serv_adr.sin_addr.s_addr=inet_addr(argv[1]);
	serv_adr.sin_port=htons(atoi(argv[2]));

    srand(time(NULL));
	while(1)
	{
        reqpac.ch = 'A' + (rand() % 26);
        reqpac.cmd = GAME_REQ;
        sendto(sock, &reqpac, sizeof(REQ_PACKET), 0, (struct sockaddr*)&serv_adr, sizeof(serv_adr));
        adr_sz = sizeof(from_adr);
        printf("[Client] Tx cmd=%d, ch=%c\n", reqpac.cmd, reqpac.ch);

        respac_sz = recvfrom(sock, &respac, sizeof(RES_PACKET), 0, (struct sockaddr*)&from_adr, &adr_sz);
	    printf("[Client] Rx cmd=%d, result=%d\n", respac.cmd, respac.result);
        if (respac.cmd == GAME_RES)
        {
            for (int i = 0; i < BOARD_SIZE; i++)
            {
                printf("+-------------------+\n");
                for (int j = 0; j < BOARD_SIZE; j++)
                {
                    if (respac.board[i][j] != '0')
                    {
                        printf("| %c ", respac.board[i][j]);
                    }
                    else
                    {
                        printf("|   ");
                    }
                }
                printf("|\n");
            }
            printf("+-------------------+\n\n");
        }
        else if (respac.cmd == GAME_END)
        {
            printf("No empty space. Exit this program.\n");
            break;
        }
        else
        {
            printf("Invalid cmd: %d\n", respac.cmd);
        }
	}
	close(sock);
    printf("Exit Client Program\n");
	return 0;
}

void error_handling(char *message)
{
	fputs(message, stderr);
	fputc('\n', stderr);
	exit(1);
}

