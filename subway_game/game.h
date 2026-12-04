/* game.h - 게임 진행 */
#ifndef GAME_H
#define GAME_H
#include "map.h"

#define MOVE_TIME 2      /* 한 정거장 이동 시간 */
#define TRANSFER_TIME 5  /* 환승 시간 */
#define HINT_TIME 3      /* 힌트 사용 시 깎이는 시간 */
#define UNDO_TIME 1      /* 되돌리기 패널티 시간 */
#define MAX_HISTORY 100  /* 되돌리기 스택 크기 */
#define NSTATE (MAX_LINE * MAX_LEN)   /* (노선, 위치) 조합의 최대 개수 */

typedef struct {
    int line;       /* 현재 노선 */
    int pos;        /* 노선 안에서의 위치 */
    int timeLeft;   /* 남은 시간 */
    int transfers;  /* 환승 횟수 */
    int hints;      /* 힌트 사용 횟수 */
    int undos;      /* 되돌리기 횟수 */
} Player;

/* 되돌리기 스택에 쌓는 한 걸음 (행동하기 전 상태) */
typedef struct {
    int line;       /* 행동 전 노선 */
    int pos;        /* 행동 전 위치 */
    int cost;       /* 그 행동에 쓴 시간 */
    int transfer;   /* 1이면 환승이었음 */
} Step;

int read_choice(void);                      /* 숫자 입력 받기 */
int read_text(char *buf, int size);         /* 한 줄 문자열 입력 받기 */
int find_best(const Map *m, int line, int pos, int path[], int *pathLen); /* 최단 시간 (다익스트라) */
int play_stage(Map *m, int *score);         /* 한 스테이지 진행, 클리어하면 1 */

#endif
