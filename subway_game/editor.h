/* editor.h - 사용자 스테이지 만들기 */
#ifndef EDITOR_H
#define EDITOR_H
#include "map.h"

#define MAX_BLOCK 5      /* 공사역 최대 개수 */
#define MAX_TIME 99      /* 제한 시간 최대값 */

int make_stage(Map *m, const char *filename);  /* 스테이지를 만들어 파일로 저장, 성공하면 1 */

#endif
