/* map.c - 노선도 파일 읽기 / 출력 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "map.h"

/* 이름으로 역 번호 찾기, 없으면 -1 */
static int find_station(const Map *m, const char *name)
{
    int i;
    for (i = 0; i < m->stationCount; i++) {
        if (strcmp(m->stations[i].name, name) == 0)
            return i;
    }
    return -1;
}

/* 역 등록 (이미 있으면 기존 번호 반환) */
static int add_station(Map *m, const char *name)
{
    int idx = find_station(m, name);
    if (idx != -1)
        return idx;
    idx = m->stationCount;
    strcpy(m->stations[idx].name, name);
    m->stations[idx].blocked = 0;
    m->stationCount++;
    return idx;
}

int load_lines(Map *m, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    int i, j;
    char buf[NAME_LEN];

    if (fp == NULL)
        return 0;

    m->stationCount = 0;
    fscanf(fp, "%d", &m->lineCount);
    for (i = 0; i < m->lineCount; i++) {
        fscanf(fp, "%31s %d", m->lines[i].name, &m->lines[i].len);
        for (j = 0; j < m->lines[i].len; j++) {
            fscanf(fp, "%31s", buf);
            m->lines[i].st[j] = add_station(m, buf);
        }
    }
    fclose(fp);
    return 1;
}

/* 스테이지 파일 형식 (한 줄에 "키 값"):
   time 30 / start 청솔 / goal 숲 / block 은행 */
int load_stage(Map *m, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char key[16], val[NAME_LEN];
    int i, idx;

    if (fp == NULL)
        return 0;

    /* 이전 스테이지의 공사 표시 지우기 */
    for (i = 0; i < m->stationCount; i++)
        m->stations[i].blocked = 0;
    m->start = m->goal = -1;
    m->timeLimit = 0;

    while (fscanf(fp, "%15s %31s", key, val) == 2) {
        if (strcmp(key, "time") == 0) {
            m->timeLimit = atoi(val);
        } else {
            idx = find_station(m, val);
            if (idx == -1) {
                printf("스테이지 파일에 없는 역 이름: %s\n", val);
                fclose(fp);
                return 0;
            }
            if (strcmp(key, "start") == 0)
                m->start = idx;
            else if (strcmp(key, "goal") == 0)
                m->goal = idx;
            else if (strcmp(key, "block") == 0)
                m->stations[idx].blocked = 1;
        }
    }
    fclose(fp);
    return (m->start != -1 && m->goal != -1 && m->timeLimit > 0);
}

int lines_of_station(const Map *m, int st, int out[])
{
    int i, j, cnt = 0;
    for (i = 0; i < m->lineCount; i++) {
        for (j = 0; j < m->lines[i].len; j++) {
            if (m->lines[i].st[j] == st) {
                out[cnt++] = i;
                break;
            }
        }
    }
    return cnt;
}

int find_pos(const Map *m, int line, int st)
{
    int j;
    for (j = 0; j < m->lines[line].len; j++) {
        if (m->lines[line].st[j] == st)
            return j;
    }
    return -1;
}

/* 노선도 출력: 현재역은 [ ], 공사 중은 (공사), 환승역은 * 표시 */
void print_map(const Map *m, int cur)
{
    int i, j, st, tmp[MAX_LINE];

    printf("\n========== 노선도 ==========\n");
    for (i = 0; i < m->lineCount; i++) {
        printf("%s: ", m->lines[i].name);
        for (j = 0; j < m->lines[i].len; j++) {
            st = m->lines[i].st[j];
            if (j > 0)
                printf(" - ");
            if (st == cur)
                printf("[%s]", m->stations[st].name);
            else
                printf("%s", m->stations[st].name);
            if (lines_of_station(m, st, tmp) > 1)
                printf("*");
            if (m->stations[st].blocked)
                printf("(공사)");
        }
        printf("\n");
    }
    printf("(* = 환승역, [ ] = 현재 위치)\n");
    printf("목적지: %s\n", m->stations[m->goal].name);
    printf("============================\n");
}
