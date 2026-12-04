/* rank.h - 랭킹 저장/출력 */
#ifndef RANK_H
#define RANK_H

#define RANK_FILE "rank.txt"   /* 전체(1스테이지부터 끝까지) 랭킹 */
                               /* 스테이지별 랭킹은 rank_stageN.txt */

void save_rank(const char *file, const char *name, int score);  /* 기록 저장 (같은 이름은 최고 점수만) */
void show_rank(const char *file, const char *title);            /* 점수 높은 순 상위 10명 출력 */

#endif
