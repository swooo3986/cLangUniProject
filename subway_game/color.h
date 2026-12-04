/* color.h - 터미널 색상 (ANSI 코드) */
#ifndef COLOR_H
#define COLOR_H

#define C_RESET "\033[0m"
#define C_RED   "\033[31m"     /* 공사역, 실패 */
#define C_GREEN "\033[1;32m"   /* 도착역, 클리어 */
#define C_YELLOW "\033[1;33m"  /* 별점, 강조 */
#define C_CUR   "\033[1;7m"    /* 현재 위치 (굵게 + 반전) */

extern int g_color;                 /* 1이면 색상 사용 */

void color_init(void);              /* 윈도우 콘솔에서 ANSI 코드 켜기 */
const char *col(const char *code);  /* 색상이 켜져 있으면 code, 꺼져 있으면 "" */
const char *line_color(int line);   /* 노선 번호별 색상 */

#endif
