/* map.h - 노선도 데이터 구조와 파일 읽기 */
#ifndef MAP_H
#define MAP_H

#define MAX_LINE 5       /* 노선 최대 개수 */
#define MAX_LEN 12       /* 한 노선의 최대 역 수 */
#define MAX_STATION 30   /* 전체 역 최대 개수 */
#define NAME_LEN 32

/* 역 하나 */
typedef struct {
    char name[NAME_LEN];
    int blocked;         /* 1이면 공사 중이라 통과 불가 */
} Station;

/* 노선 하나 (역 번호를 순서대로 저장) */
typedef struct {
    char name[NAME_LEN];
    int len;
    int st[MAX_LEN];
} Line;

/* 전체 지도 + 현재 스테이지 정보 */
typedef struct {
    Station stations[MAX_STATION];
    int stationCount;
    Line lines[MAX_LINE];
    int lineCount;
    int start;           /* 출발역 번호 */
    int goal;            /* 도착역 번호 */
    int timeLimit;       /* 제한 시간(분) */
} Map;

int find_station(const Map *m, const char *name); /* 이름으로 역 번호 찾기 (없으면 -1) */
int load_lines(Map *m, const char *filename);   /* lines.txt 읽기 */
int load_stage(Map *m, const char *filename);   /* stageN.txt 읽기 */
int lines_of_station(const Map *m, int st, int out[]); /* 그 역을 지나는 노선들 */
int find_pos(const Map *m, int line, int st);   /* 노선 안에서 역의 위치 (없으면 -1) */
void print_map(const Map *m, int cur);          /* 노선도 출력 (cur: 현재역, -1이면 표시 안 함) */

#endif
