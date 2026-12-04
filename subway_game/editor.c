/* editor.c - 사용자 스테이지 만들기 */
#include <stdio.h>
#include "editor.h"
#include "game.h"

#define AUTO_SLACK 6     /* 자동 제한 시간 = 최단 시간 + AUTO_SLACK */

//print all stations with numbers (5 per row)
//m: map
static void print_station_list(const Map *m)
{
    int i;
    printf("\n----- 역 번호 -----\n");
    for (i = 0; i < m->stationCount; i++) {
        printf("%2d.%-8s", i + 1, m->stations[i].name);
        if (i % 5 == 4 || i == m->stationCount - 1)
            printf("\n");
    }
}

//ask station number
//m: map
//msg: question to print
//return: station index, -1 if canceled (0 or empty input)
static int ask_station(const Map *m, const char *msg)
{
    int n;
    while (1) {
        printf("%s (번호, 0: 취소/끝) > ", msg);
        n = read_choice();
        if (n == 0 || n == -1)
            return -1;
        //exception handling: out of range
        if (n < 1 || n > m->stationCount) {
            printf("1~%d 중에서 골라주세요.\n", m->stationCount);
            continue;
        }
        return n - 1;
    }
}

//make a new stage by choosing start, goal, blocked stations and time
//checks with Dijkstra that the stage can be cleared before saving
//m: map (load_lines must be called first, stage info is overwritten)
//filename: stage file to create
//return: 1 if saved, 0 if canceled or failed
int make_stage(Map *m, const char *filename)
{
    int block[MAX_BLOCK], nBlock = 0;
    int i, st, t, best, lineList[MAX_LINE];
    int path[NSTATE], len;
    FILE *fp;

    //clear previous stage info
    for (i = 0; i < m->stationCount; i++)
        m->stations[i].blocked = 0;
    m->start = m->goal = -1;

    printf("\n===== 스테이지 만들기 (%s) =====\n", filename);
    print_map(m, -1);
    print_station_list(m);

    //start / goal
    m->start = ask_station(m, "출발역");
    if (m->start == -1)
        return 0;
    while (1) {
        m->goal = ask_station(m, "도착역");
        if (m->goal == -1)
            return 0;
        //exception handling: same as start
        if (m->goal != m->start)
            break;
        printf("출발역과 도착역이 같을 수 없습니다.\n");
    }

    //blocked stations
    printf("공사역을 최대 %d개 고르세요.\n", MAX_BLOCK);
    while (nBlock < MAX_BLOCK) {
        st = ask_station(m, "공사역");
        if (st == -1)
            break;
        //exception handling: start/goal cannot be blocked
        if (st == m->start || st == m->goal) {
            printf("출발역/도착역은 공사역으로 할 수 없습니다.\n");
            continue;
        }
        //exception handling: already chosen
        if (m->stations[st].blocked) {
            printf("이미 고른 역입니다.\n");
            continue;
        }
        m->stations[st].blocked = 1;
        block[nBlock++] = st;
    }

    //check the stage can be cleared (same start line as play_stage)
    lines_of_station(m, m->start, lineList);
    best = find_best(m, lineList[0], find_pos(m, lineList[0], m->start), path, &len);
    //exception handling: goal unreachable
    if (best < 0) {
        printf("공사역 때문에 도착역까지 갈 수 없습니다. 저장하지 않았습니다.\n");
        return 0;
    }
    print_map(m, m->start);
    printf("최단 시간: %d분\n", best);

    //time limit (empty input = automatic)
    while (1) {
        printf("제한 시간 (%d~%d, Enter: 자동 %d분) > ", best, MAX_TIME,
               best + AUTO_SLACK > MAX_TIME ? MAX_TIME : best + AUTO_SLACK);
        t = read_choice();
        if (t == -1) {
            t = best + AUTO_SLACK > MAX_TIME ? MAX_TIME : best + AUTO_SLACK;
            break;
        }
        //exception handling: impossible or too long time
        if (t >= best && t <= MAX_TIME)
            break;
        printf("%d~%d 사이로 입력하세요. (최단 시간보다 짧으면 깰 수 없어요)\n", best, MAX_TIME);
    }
    //exception handling: best route longer than MAX_TIME
    if (t < best) {
        printf("최단 시간이 너무 깁니다. 저장하지 않았습니다.\n");
        return 0;
    }

    //save stage file (same format as stage1.txt)
    fp = fopen(filename, "w");
    //exception handling
    if (fp == NULL) {
        printf("Error: Failed to create file %s\n", filename);
        return 0;
    }
    fprintf(fp, "time %d\n", t);
    fprintf(fp, "start %s\n", m->stations[m->start].name);
    fprintf(fp, "goal %s\n", m->stations[m->goal].name);
    for (i = 0; i < nBlock; i++)
        fprintf(fp, "block %s\n", m->stations[block[i]].name);
    fclose(fp);
    printf("%s 저장 완료! 게임 시작/스테이지 선택에서 플레이할 수 있어요.\n", filename);
    return 1;
}
