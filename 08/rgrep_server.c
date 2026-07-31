// (2020113673, 최지훈)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

// cmd types
#define GREP_REQ 1 // Client -> Server
#define GREP_RES 2 // Server -> Client
#define GREP_END 3 // Server -> Client
#define GREP END ACK 4 // Server Client


// Remote Grep Reqeust (Client -> Server)
typedef struct
{
int cmd; // GREP_REQ, GREP_END
char options[100]; // "옵션 검색어 파일이름"
} REQ_PACKET;

// Remote Grep Response (Server -> Client)
typedef struct
{
int cmd;
int result;
char matched_lines [2048];
} RES_PACKET;

void error_handling(char *message);

int search_keyword(char *req_option, char *buf)
{
   char option[3] = {0};
   char searchword[50] = {0};
   char filename[50] = {0};

   int search_count = 0; // 검색된 라인수 저장
   int line_cnt = 1; // 라인번호 출력
   char line[200]; // 파일에서 한 라인씩 읽기 위한 버퍼
   char matched_line[250]; // 검색된 결과 저장(라인번호 + 파일 내용)
  
    memset(line, 0, sizeof(line));
    memset(matched_line, 0, sizeof(matched_line));
  
  
  
    // req_packet.options 내용을 공백 기준으로 분리함
    sscanf(req_option, "%s %s %s", option, searchword, filename)

    FILE *fp = fopen(filename, "r");
    if(fp == NULL)
    {
        printf("File not found: %s\n", filename);
        strcpy(buf, filename);
        return -1; // file not found
    }
    else
    {

        // 파일이 존재하는 경우: 검색 결과를 저장
        while(fgets(line, sizeof(line), fp) != NULL)
        {
            if(strcmp(option, "-n") == 0)
            {}
    }
    // -n 옵션: 라인번호 파일 내용
    if (strstr(line, searchword) != NULL)
    sprintf(matched_line, "%3d: %s", line_cnt, line);
    85 #ifdef DEBUG
    86 printf("%s", matched_line);
    87 #endif
    88 strcat(buf, matched_line); // res_packet.resultsO||
    추가
    89 search_count++;
    90 }
    91 }
    92 else if(strcmp(option, "-v") == 0)
    93 {
    94
    95 }
    96
    if (strstr(line, searchword) == NULL)
    sprintf(matched_line, "%3d: %s", line_cnt, line);
    97 #ifdef DEBUG
    98 printf("%s", matched_line);
    99 #endif
    100 strcat(buf, matched_line); // res_packet.results에 추
    가
    101 search_count++;
    102 }
    103 }
    104
    105
    else if(strcmp(option, "-i") == 0)
    }
    106
    107
    108
    // -i 옵션: 라인번호 대소문자 구분 없이 검색
    if (strcasestr(line, searchword) != NULL)
    {