// (2020113673, 최지훈)
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

void *recv_msg(void *arg);
void *send_msg(void *arg);
void error_handling(char *msg);

#define	ROW	7
#define COL 7

#define	GAME_READY		0
#define	GAME_REQUEST	1
#define	GAME_RESPONSE	2
#define	GAME_END		3	

#define	FAIL		0
#define	SUCCESS		1

typedef struct {
	int cmd;
	int row;
	int col;
}REQ_PACKET;

typedef struct {
	int cmd;
	int board[ROW][COL];
    int result;
}RES_PACKET;

int sock;
sem_t sem_sync;

int main(int argc, char *argv[])
{
    srand(time(NULL));
    struct sockaddr_in serv_addr;
    pthread_t snd_thread, rcv_thread;

    if(argc!=3)
    {
        printf("Usage : %s <IP> <port>\n", argv[0]);
        exit(1);
    }

    sock = socket(PF_INET, SOCK_STREAM, 0);
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = inet_addr(argv[1]);
    serv_addr.sin_port = htons(atoi(argv[2]));

    if(connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) == -1)
        error_handling("connect() error");

    sem_init(&sem_sync, 0, 0);

    pthread_create(&rcv_thread, NULL, recv_msg, NULL);
    pthread_create(&snd_thread, NULL, send_msg, NULL);

    pthread_join(rcv_thread, NULL);
    pthread_cancel(snd_thread);

    close(sock);
    sem_destroy(&sem_sync);
    return 0;
}

void *recv_msg(void *arg)
{
    RES_PACKET res_pac;
    while(read(sock, &res_pac, sizeof(res_pac)) > 0)
    {
        printf("[Rx] cmd: %d, result: %d\n", res_pac.cmd, res_pac.result);
        if (res_pac.cmd == GAME_READY)
        {
            printf("+---------------------------+\n");
            for (int i = 0; i < ROW; i++)
            {
                for (int j = 0; j < COL; j++)
                {
                    printf("| %d ", res_pac.board[i][j]);
                }
                printf("|\n");
                printf("+---------------------------+\n");
            }
            sem_post(&sem_sync);
        }
        else if (res_pac.cmd == GAME_RESPONSE)
        {
            printf("+---------------------------+\n");
            for (int i = 0; i < ROW; i++)
            {
                for (int j = 0; j < COL; j++)
                {
                    printf("| %d ", res_pac.board[i][j]);
                }
                printf("|\n");
                printf("+---------------------------+\n");
            }
            sem_post(&sem_sync);
        }
        else if (res_pac.cmd == GAME_END)
        {
            printf("GAME_END. Game is over!\n");
            printf("+---------------------------+\n");
            for (int i = 0; i < ROW; i++)
            {
                for (int j = 0; j < COL; j++)
                {
                    printf("| %d ", res_pac.board[i][j]);
                }
                printf("|\n");
                printf("+---------------------------+\n");
            }
            break;
        }
    }
    return NULL;
}

void *send_msg(void *arg)
{
    REQ_PACKET req_pac;
    while(1)
    {
        sem_wait(&sem_sync);
        
        req_pac.cmd = GAME_REQUEST;
        req_pac.row = rand() % ROW;
        req_pac.col = rand() % COL;
        write(sock, &req_pac, sizeof(req_pac));
        printf("[Tx] cmd: %d, index(%d, %d)\n", req_pac.cmd, req_pac.row, req_pac.col);
        
        sleep(1);
    }
    return NULL;
}

void error_handling(char *msg)
{
    fputs(msg, stderr);
    fputc('\n', stderr);
    exit(1);
}