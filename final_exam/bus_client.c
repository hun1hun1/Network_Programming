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

#define ROWS 2
#define COLS 10

void *recv_msg(void *arg);
void *send_msg(void *arg);
void error_handling(char *msg);
void display_seats(int seats[ROWS][COLS]);

#define MAX_CLNT 3
#define MAX_SEATS (ROWS *COLS)
//	cmd	값
#define RESERVE_START 0 //	예약 시작:	Server	->	Client
#define RESERVE_REQ 1			//	예약 요청:	Client	->	Server	
#define RESERVE_RES 2			//	예약 결과:	Server	->	Client	
#define RESERVE_END 3			//	예약 종료:	모든 자리가 예약된 경우 Server	->	Client	
//	result	값
#define SUCCESS 0 //	빈 좌석을 예약한 경우
#define OCCUPIED 1 // 다른 클라이언트가 이미 예약한 경우
#define CANCEL_BROKER_SEAT 2 //	암표상이 예약한 좌석을 사이버 수사대가 변경
#define PASS 3 //	사이버 수사대는 빈 좌석은 건너뜀
typedef struct
{
				int cmd;
				int seatno;		//	예약할 좌석 번호(1~20	사이 숫자)
                int seats[ROWS][COLS];
				int result;
} PACKET;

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
    PACKET res_pac;
    while(read(sock, &res_pac, sizeof(res_pac)) > 0)
    {
        if (res_pac.cmd == RESERVE_START)
        {
            printf("[Rx] RESERVE_START(%d) received\n", res_pac.cmd);
            display_seats(res_pac.seats);
            sem_post(&sem_sync);
        }
        else if (res_pac.cmd == RESERVE_RES)
        {
            printf("[Rx] RESERVE_RES(%d), seatno: %d, result: %d\n", res_pac.cmd, res_pac.seatno, res_pac.result);
            display_seats(res_pac.seats);
            sem_post(&sem_sync);
        }
        else if (res_pac.cmd == RESERVE_END)
        {
            printf("[Rx] RESERVE_END(%d)\n", res_pac.cmd);
            display_seats(res_pac.seats);
            break;
        }
    }
    return NULL;
}

void *send_msg(void *arg)
{
    PACKET req_pac;
    while(1)
    {
        sem_wait(&sem_sync);
        
        req_pac.cmd = RESERVE_REQ;
        int row = rand() % ROWS;
        int col = rand() % COLS;
        req_pac.seatno = row * 10 + col + 1;
        write(sock, &req_pac, sizeof(req_pac));
        printf("[Tx] RESERVE_REQ(%d), seatno: %d\n", req_pac.cmd, req_pac.seatno);
        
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

void display_seats(int seats[ROWS][COLS])
{
	printf("+-----------------------------------------------------------+\n");
	for (int i = 0; i < ROWS; i++) 
	{
		for (int j = 0; j < COLS; j++)
		{
			printf("| %3d ", (i * 10) + (j + 1));
		}
		printf("|");
		printf("\n");
		printf("+-----+-----+-----+-----+-----+-----+-----+-----+-----+-----+\n");

		for (int k = 0; k < COLS; k++)
		{
			if(seats[i][k] == 0)
				printf("| %3s ", " ");
			else if(seats[i][k] == -1)
				printf("| %3s ", "B");	// 암표상 			
			else if (seats[i][k] == 5)
				printf("| %3s ", "C1");
			else if(seats[i][k] == 6)
				printf("| %3s ", "C2"); 
		}
		printf("|");
		printf("\n");
		printf("+-----------------------------------------------------------+\n");
	}
}


