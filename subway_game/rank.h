/* rank.h - 랭킹 저장/출력 */
#ifndef RANK_H
#define RANK_H

void save_rank(const char *name, int score);  /* rank.txt 맨 뒤에 추가 */
void show_rank(void);                         /* 점수 높은 순 상위 10명 출력 */

#endif
