/* game.h - 게임 진행 */
#ifndef GAME_H
#define GAME_H
#include "map.h"

#define MOVE_TIME 2      /* 한 정거장 이동 시간 */
#define TRANSFER_TIME 5  /* 환승 시간 */
#define HINT_TIME 3      /* 힌트 사용 시 깎이는 시간 */

typedef struct {
    int line;       /* 현재 노선 */
    int pos;        /* 노선 안에서의 위치 */
    int timeLeft;   /* 남은 시간 */
    int transfers;  /* 환승 횟수 */
    int hints;      /* 힌트 사용 횟수 */
} Player;

int read_choice(void);                      /* 숫자 입력 받기 */
int play_stage(Map *m, int *score);         /* 한 스테이지 진행, 클리어하면 1 */

#endif
