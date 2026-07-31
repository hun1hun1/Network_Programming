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

#define MAX_CLNT 3
#define ROWS 2
#define COLS 10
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

int seats[ROWS][COLS] = {0};
pthread_t tid[3];
int clnt_cnt = 0;
int clnt_socks[MAX_CLNT];
pthread_mutex_t mutx = PTHREAD_MUTEX_INITIALIZER;
int seat_cnt = 0;

void *handle_clnt(void *arg);
void broadcast_response(PACKET *res_pac);
void error_handling(char *msg);
void display_seats(int seats[ROWS][COLS]);

int main(int argc, char *argv[])
{
    srand(time(NULL));
    int serv_sock, clnt_sock;
    struct sockaddr_in serv_adr, clnt_adr;
    socklen_t clnt_adr_sz;
    if(argc!=2)
    {
        printf("Usage : %s <port>\n", argv[0]);
        exit(1);
    }
    serv_sock = socket(PF_INET, SOCK_STREAM, 0);

    memset(&serv_adr, 0, sizeof(serv_adr));
    serv_adr.sin_family = AF_INET;
    serv_adr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_adr.sin_port = htons(atoi(argv[1]));
    if (bind(serv_sock, (struct sockaddr*)&serv_adr, sizeof(serv_adr)) == -1)
        error_handling("bind() error");
    if(listen(serv_sock, 5) == -1)
        error_handling("listen() error");

    int dark_cnt = 0;
    int row = 0;
    int col = 0;

    while (dark_cnt < 4)
    {
        row = rand() % ROWS;
        col = rand() % COLS;
        if (seats[row][col] == 0)
        {
            seats[row][col] = -1;
            dark_cnt++;
        }
    }
    display_seats(seats);

    while(1)
    {
    while(clnt_cnt < 3)
    {
        clnt_adr_sz = sizeof(clnt_adr);
        clnt_sock = accept(serv_sock, (struct sockaddr*)&clnt_adr, &clnt_adr_sz);

        pthread_mutex_lock(&mutx);
        clnt_socks[clnt_cnt] = clnt_sock;
        PACKET pac;
        pac.cmd = RESERVE_START;
        pac.result = SUCCESS;
        memcpy(pac.seats, seats, sizeof(seats));
        write(clnt_socks[clnt_cnt], &pac, sizeof(pac));
        printf("[Tx] RESERVE_START(%d), client: %d", pac.cmd, clnt_sock);
        pthread_create(&tid[clnt_cnt], NULL, handle_clnt, (void*)&clnt_socks[clnt_cnt]);
        clnt_cnt++;
        pthread_mutex_unlock(&mutx);
    }

    for(int i = 0; i < 3; i++)
    {
        pthread_join(tid[i], NULL);
    }

    for (int i = 0; i < 3; i++)
    {
        printf("Close client_sock: %d, client_cnt: %d\n", clnt_socks[i], --clnt_cnt);
        close(clnt_socks[i]);
    }
    }

    close(serv_sock);
    return 0;
}

void *handle_clnt(void *arg)
{
    int clnt_sock = *((int*)arg);
    PACKET req_pac;
    PACKET res_pac;
    int row, col;

    while(read(clnt_sock, &req_pac, sizeof(req_pac)) > 0)
    {
        if (req_pac.cmd != RESERVE_REQ) continue;
        if (req_pac.seatno > 10)
        {
            row = 1;
            col = req_pac.seatno - 11;
        }
        else if (req_pac.seatno <= 10)
        {
            row = 0;
            col = req_pac.seatno - 1;
        }
       
        if (clnt_sock == 4)
        {
            if (seats[row][col] == -1)
            {
                pthread_mutex_lock(&mutx);
                seats[row][col] = 0;
                pthread_mutex_unlock(&mutx);
                res_pac.result = CANCEL_BROKER_SEAT;
                display_seats(seats);
                printf("[Rx] RESERVE_REQ(%d), client: 4, seatno: %d => [%d][%d]: Police canceled Broker's seat.\n", req_pac.cmd, req_pac.seatno, row, col);
            }
            else if (seats[row][col] == 0)
            {
                res_pac.result = PASS;
                printf("[Rx] RESERVE_REQ(%d), client: 4, seatno: %d => [%d][%d]: Police skipped.\n", req_pac.cmd, req_pac.seatno, row, col);
            }
            else
            {
                res_pac.result = OCCUPIED;
                printf("[Rx] RESERVE_REQ(%d), client: 4, seatno: %d => [%d][%d]: Another client reserve.\n", req_pac.cmd, req_pac.seatno, row, col);
            }
        }
        else
        {
            if (seats[row][col] == 0)
            {
                pthread_mutex_lock(&mutx);
                seats[row][col] = clnt_sock;
                pthread_mutex_unlock(&mutx);
                res_pac.result = SUCCESS;
                display_seats(seats);
                seat_cnt++;
                printf("[Rx] RESERVE_REQ(%d), client: %d, seatno: %d => [%d][%d]: Reservation Success.\n", req_pac.cmd, clnt_sock, req_pac.seatno, row, col);
            }
            else if (seats[row][col] == -1)
            {
                res_pac.result = OCCUPIED;
                printf("[Rx] RESERVE_REQ(%d), client: %d, seatno: %d => [%d][%d]: Broker reserved.\n", req_pac.cmd, clnt_sock, req_pac.seatno, row, col);
            }
            else
            {
                res_pac.result = OCCUPIED;
                printf("[Rx] RESERVE_REQ(%d), client: %d, seatno: %d => [%d][%d]: Another client reserved.\n", req_pac.cmd, clnt_sock, req_pac.seatno, row, col);
            }
        }

        pthread_mutex_lock(&mutx);
        memcpy(res_pac.seats, seats, sizeof(seats));
        pthread_mutex_unlock(&mutx);

        res_pac.cmd = RESERVE_RES;
        res_pac.seatno = req_pac.seatno;
        write(clnt_sock, &res_pac, sizeof(res_pac));
        printf("[Tx] RESERVE_RES(%d), client: %d, result: %d\n", res_pac.cmd, clnt_sock, res_pac.result);

        if (seat_cnt == MAX_SEATS)
        {
            res_pac.cmd = RESERVE_END;
            res_pac.result = 0;
            broadcast_response(&res_pac);
            break;
        }
    }

    return NULL;
}

void broadcast_response(PACKET *res_pac)
{
    for (int i = 0; i < clnt_cnt; i++) 
    {
        write(clnt_socks[i], res_pac, sizeof(*res_pac));
        printf("[Tx] RESERVE_END(%d), client: %d, result: %d\n",
               res_pac->cmd, clnt_socks[i], res_pac->result);
    }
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
