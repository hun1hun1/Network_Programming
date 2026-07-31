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

int board[ROW][COL] = {0};
pthread_t tid[3];
int clnt_cnt = 0;
int clnt_socks[3];
pthread_mutex_t mutx = PTHREAD_MUTEX_INITIALIZER;
int board_cnt = 0;
int ids[3] = {4, 5, 6};

void *handle_clnt(void *arg);
void broadcast_response(RES_PACKET *res_pac);
void error_handling(char *msg);
void dfs(int r, int c, int id, int visited[ROW][COL], 
         int *count, int coords[][2], int *coord_cnt);
void print_continuous_spaces();

int main(int argc, char *argv[])
{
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

    printf("+---------------------------+\n");
    for (int i = 0; i < ROW; i++)
    {
        for (int j = 0; j < COL; j++)
        {
            printf("| %d ", board[i][j]);
        }
        printf("|\n");
        printf("+---------------------------+\n");
    }
    printf("Occupied: %d\n", board_cnt);

    while(clnt_cnt < 3)
    {
        clnt_adr_sz = sizeof(clnt_adr);
        clnt_sock = accept(serv_sock, (struct sockaddr*)&clnt_adr, &clnt_adr_sz);

        pthread_mutex_lock(&mutx);
        clnt_socks[clnt_cnt] = clnt_sock;
        RES_PACKET ready = { GAME_READY, {{0}}, 0 };
        write(clnt_socks[clnt_cnt], &ready, sizeof(ready));
        printf("[Tx] cmd: %d, client_id: %d, result: %d\n", ready.cmd, clnt_sock % 3 + 4, ready.result);
        pthread_create(&tid[clnt_cnt], NULL, handle_clnt, (void*)&clnt_socks[clnt_cnt]);
        clnt_cnt++;
        pthread_mutex_unlock(&mutx);
    }

    for(int i = 0; i < 3; i++)
    {
        pthread_join(tid[i], NULL);
    }

    print_continuous_spaces();

    RES_PACKET end;
    end.cmd = GAME_END;
    end.result = SUCCESS;
    pthread_mutex_lock(&mutx);
    memcpy(end.board, board, sizeof(board));
    pthread_mutex_unlock(&mutx);
    for(int i = 0; i < 3; i++)
    {
        write(clnt_socks[i], &end, sizeof(end));
        printf("[Tx] cmd: %d, client_id %d, result: %d\n", end.cmd, clnt_socks[i] % 3 + 4, end.result);
    }

    for (int i = 0; i < 3; i++)
    {
        printf("Close client_sock: %d, client_cnt: %d\n", clnt_socks[i] % 3 + 4, --clnt_cnt);
        close(clnt_socks[i]);
    }

    close(serv_sock);
    return 0;
}

void *handle_clnt(void *arg)
{
    int clnt_sock = *((int*)arg);
    REQ_PACKET req_pac;
    RES_PACKET res_pac;

    while(read(clnt_sock, &req_pac, sizeof(req_pac)) > 0)
    {
        printf("[Rx] client: %d, cmd: %d, index:(%d, %d)\n", clnt_sock % 3 + 4, req_pac.cmd, req_pac.row, req_pac.col);
        if (req_pac.cmd != GAME_REQUEST) continue;

        pthread_mutex_lock(&mutx);
        if (board[req_pac.row][req_pac.col] == 0)
        {
            board[req_pac.row][req_pac.col] = (clnt_sock % 3) + 4;
            res_pac.result = SUCCESS;
            board_cnt++;
        }
        else
        {
            res_pac.result = FAIL;
            printf("[Client %d] already chose.(%d, %d)\n", clnt_sock % 3 + 4, req_pac.row, req_pac.col);
        }

        printf("+---------------------------+\n");
        for (int i = 0; i < ROW; i++)
        {
            for (int j = 0; j < COL; j++)
            {
                printf("| %d ", board[i][j]);
            }
            printf("|\n");
            printf("+---------------------------+\n");
        }
        printf("Occupied: %d\n", board_cnt);

        res_pac.cmd = GAME_RESPONSE;
        memcpy(res_pac.board, board, sizeof(board));
        pthread_mutex_unlock(&mutx);

        broadcast_response(&res_pac);
        
        if (board_cnt == 49)
        {
            printf("Game board is full. Game is over.\n");
            break;
        }
    }

    return NULL;
}

void broadcast_response(RES_PACKET *res_pac)
{
    for (int i = 0; i < clnt_cnt; i++) 
    {
        write(clnt_socks[i], res_pac, sizeof(*res_pac));
        printf("[Tx] cmd: %d, client_id: %d, result: %d\n",
               res_pac->cmd, clnt_socks[i]%3+4, res_pac->result);
    }
}

void error_handling(char *msg)
{
    fputs(msg, stderr);
    fputc('\n', stderr);
    exit(1);
}

void dfs(int r, int c, int id, int visited[ROW][COL], 
         int *count, int coords[][2], int *coord_cnt) 
{
    static const int dr[4] = {-1,1,0,0};
    static const int dc[4] = {0,0,-1,1};
    visited[r][c] = 1;
    coords[(*coord_cnt)][0] = r;
    coords[(*coord_cnt)][1] = c;
    (*coord_cnt)++;
    (*count)++;
    for (int d = 0; d < 4; d++) {
        int nr = r + dr[d], nc = c + dc[d];
        if (nr<0 || nr>=ROW || nc<0 || nc>=COL) continue;
        if (!visited[nr][nc] && board[nr][nc] == id) {
            dfs(nr, nc, id, visited, count, coords, coord_cnt);
        }
    }
}

void print_continuous_spaces() 
{
    int visited[ROW][COL];
    int show[ROW][COL];
    for (int ci = 0; ci < 3; ci++) {
        int id = ids[ci];
        // 초기화
        memset(visited, 0, sizeof(visited));
        memset(show,    0, sizeof(show));

        // 각 연결 컴포넌트 탐색
        for (int i = 0; i < ROW; i++) {
            for (int j = 0; j < COL; j++) {
                if (!visited[i][j] && board[i][j] == id) {
                    int count = 0, coord_cnt = 0;
                    // 최대 49개 좌표 저장 가능
                    int coords[ROW*COL][2];
                    dfs(i, j, id, visited, &count, coords, &coord_cnt);

                    // 2개 이상인 컴포넌트만 show
                    if (count >= 2) {
                        for (int k = 0; k < coord_cnt; k++) {
                            int r = coords[k][0], c = coords[k][1];
                            show[r][c] = 1;
                        }
                    }
                }
            }
        }

        // 출력
        printf("\n[Client %d] Continuous Space\n", id);
        printf("+---------------------------+\n");
        for (int i = 0; i < ROW; i++) {
            for (int j = 0; j < COL; j++) {
                if (show[i][j])
                    printf("| %d ", id);
                else
                    printf("|   ");
            }
            printf("|\n");
            printf("+---------------------------+\n");
        }
        // 전체 show된 셀 개수
        int total = 0;
        for (int i = 0; i < ROW; i++)
            for (int j = 0; j < COL; j++)
                if (show[i][j]) total++;
        printf("Space size: %d\n", total);
    }
}