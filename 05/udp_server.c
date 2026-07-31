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
	int serv_sock;
    REQ_PACKET reqpac;
    RES_PACKET respac;
	socklen_t clnt_adr_sz;
	struct sockaddr_in serv_adr, clnt_adr;
	
	if(argc!=2){
		printf("Usage : %s <port>\n", argv[0]);
		exit(1);
	}
	serv_sock=socket(PF_INET, SOCK_DGRAM, 0);

	if(serv_sock==-1)
		error_handling("UDP socket creation error");

	memset(&serv_adr, 0, sizeof(serv_adr));
	serv_adr.sin_family=AF_INET;
	serv_adr.sin_addr.s_addr=htonl(INADDR_ANY);
	serv_adr.sin_port=htons(atoi(argv[1]));

	if(bind(serv_sock, (struct sockaddr*)&serv_adr, sizeof(serv_adr)) == -1)
		error_handling("bind() error");

    char answer[BOARD_SIZE][BOARD_SIZE];
    int result_count = 0;
    srand(time(NULL));
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            answer[i][j] = 'A' + (rand() % 26);
            respac.board[i][j] = '0';
        }
    }

    for (int r = 0; r < BOARD_SIZE; r++)
    {
        printf("+-------------------+ +-------------------+\n");
        for (int s = 0; s < BOARD_SIZE; s++)
        {
            printf("| %c ", answer[r][s]);
        }
        printf("| ");
        for (int t = 0; t < BOARD_SIZE; t++)
        {
            if (respac.board[r][t] != '0')
            {
                printf("| %c ", respac.board[r][t]);
            }
            else
            {
                printf("|   ");
            }
        }
        printf("|\n");
    }
    printf("+-------------------+ +-------------------+\n\n");

	while(1)
	{
		clnt_adr_sz = sizeof(clnt_adr);
        recvfrom(serv_sock, &reqpac, sizeof(REQ_PACKET), 0, (struct sockaddr *)&clnt_adr, &clnt_adr_sz);
        printf("[Server] Rx cmd=%d, ch=%c\n", reqpac.cmd, reqpac.ch);

        if (result_count == 25)
        {
            respac.cmd = GAME_END;
            respac.result = 0;
            printf("[Server] Tx cmd=%d, result=%d\n", respac.cmd, respac.result);
            printf("No empty space. Exit this program.\n");

            sendto(serv_sock, &respac, sizeof(RES_PACKET), 0, (struct sockaddr *)&clnt_adr, clnt_adr_sz);
            break;
        }

        if (reqpac.cmd == GAME_REQ)
        {
            respac.result = 0;
            for (int p = 0; p < BOARD_SIZE; p++)
            {
                for (int q = 0; q < BOARD_SIZE; q++)
                {
                    if (answer[p][q] == reqpac.ch)
                    {
                        if (respac.board[p][q] == reqpac.ch)
                        {
                            respac.result++;
                        }
                        else
                        {
                            respac.result++;
                            result_count++;
                            respac.board[p][q] = reqpac.ch;
                        }
                    }
                }
            }
            
            respac.cmd = GAME_RES;
            
            sendto(serv_sock, &respac, sizeof(RES_PACKET), 0, (struct sockaddr *)&clnt_adr, clnt_adr_sz);
            printf("[Server] Tx cmd=%d, result=%d\n", respac.cmd, respac.result);
            for (int u = 0; u < BOARD_SIZE; u++)
            {
                printf("+-------------------+ +-------------------+\n");
                for (int v = 0; v < BOARD_SIZE; v++)
                {
                    printf("| %c ", answer[u][v]);
                }
                printf("| ");
                for (int y = 0; y < BOARD_SIZE; y++)
                {
                    if (respac.board[u][y] != '0')
                    {
                        printf("| %c ", respac.board[u][y]);
                    }
                    else
                    {
                        printf("|   ");
                    }
                }
                printf("|\n");
            }
            printf("+-------------------+ +-------------------+\n\n");

            sleep(1);
        }
        else
        {
            printf("Invalid cmd: %d\n", reqpac.cmd);
        }
	}
	close(serv_sock);
    printf("Exit Server Program\n");
	return 0;
}

void error_handling(char *message)
{
	fputs(message, stderr);
	fputc('\n', stderr);
	exit(1);
}

