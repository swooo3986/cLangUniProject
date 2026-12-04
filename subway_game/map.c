/* map.c - 노선도 파일 읽기 / 출력 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "map.h"
#include "color.h"

//find station index by name
//m: map
//name: station name to find
//return: station index if found, -1 if not found
int find_station(const Map *m, const char *name)
{
    int i;
    //linear search over registered stations
    for (i = 0; i < m->stationCount; i++) {
        if (strcmp(m->stations[i].name, name) == 0)
            return i;
    }
    return -1;
}

//register station (transfer stations are merged by same name)
//m: map
//name: station name to add
//return: station index (existing index if already registered), -1 if failed
static int add_station(Map *m, const char *name)
{
    int idx = find_station(m, name);
    //already registered -> reuse index (this is how transfer stations work)
    if (idx != -1)
        return idx;
    //exception handling
    if (m->stationCount >= MAX_STATION) {
        printf("Error: Too many stations (max %d)\n", MAX_STATION);
        return -1;
    }
    //add new station
    idx = m->stationCount;
    strcpy(m->stations[idx].name, name);
    m->stations[idx].blocked = 0;
    m->stationCount++;
    return idx;
}

//load lines from file
//m: map
//filename: filename of the file to load
//return: 1 if successful, 0 if failed
int load_lines(Map *m, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    int i, j;
    char buf[NAME_LEN];
    //exception handling
    if (fp == NULL) {
        printf("Error: Failed to open file %s\n", filename);
        return 0;
    }
    //read line count
    m->stationCount = 0;
    m->start = m->goal = -1;   //no stage loaded yet
    if (fscanf(fp, "%d", &m->lineCount) != 1 || m->lineCount <= 0 || m->lineCount > MAX_LINE) {
        printf("Error: Invalid line count in %s (1~%d)\n", filename, MAX_LINE);
        fclose(fp);
        return 0;
    }
    //read file and add station
    for (i = 0; i < m->lineCount; i++) {
        //read line name and station count
        if (fscanf(fp, "%31s %d", m->lines[i].name, &m->lines[i].len) != 2 ||
            m->lines[i].len <= 0 || m->lines[i].len > MAX_LEN) {
            printf("Error: Invalid line format in %s (line %d)\n", filename, i + 1);
            fclose(fp);
            return 0;
        }
        for (j = 0; j < m->lines[i].len; j++) {
            if (fscanf(fp, "%31s", buf) != 1) {
                printf("Error: Missing station name in %s (%s)\n", filename, m->lines[i].name);
                fclose(fp);
                return 0;
            }
            //add station to map
            m->lines[i].st[j] = add_station(m, buf);
            if (m->lines[i].st[j] == -1) {
                fclose(fp);
                return 0;
            }
        }
    }
    fclose(fp);
    return 1;
}

//load stage from file
//file format (one "key value" per line): time 30 / start 청솔 / goal 숲 / block 은행
//m: map (load_lines must be called first)
//filename: filename of the stage file
//return: 1 if successful, 0 if failed
int load_stage(Map *m, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char key[16], val[NAME_LEN];
    int i, idx;
    //exception handling
    if (fp == NULL) {
        printf("Error: Failed to open file %s\n", filename);
        return 0;
    }

    //clear previous stage's blocked stations
    for (i = 0; i < m->stationCount; i++)
        m->stations[i].blocked = 0;
    m->start = m->goal = -1;
    m->timeLimit = 0;

    //read "key value" pairs
    while (fscanf(fp, "%15s %31s", key, val) == 2) {
        if (strcmp(key, "time") == 0) {
            m->timeLimit = atoi(val);
            continue;
        }
        //station name must exist in lines.txt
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
        else
            printf("Warning: Unknown key '%s' in %s (ignored)\n", key, filename);
    }
    fclose(fp);

    //exception handling: required values missing
    if (m->start == -1 || m->goal == -1 || m->timeLimit <= 0) {
        printf("Error: %s needs time, start, goal\n", filename);
        return 0;
    }
    return 1;
}

//find all lines passing through a station
//m: map
//st: station index
//out: array to store line indexes (size MAX_LINE)
//return: number of lines found (2 or more means transfer station)
int lines_of_station(const Map *m, int st, int out[])
{
    int i, j, cnt = 0;
    for (i = 0; i < m->lineCount; i++) {
        for (j = 0; j < m->lines[i].len; j++) {
            //station found on this line -> record and go to next line
            if (m->lines[i].st[j] == st) {
                out[cnt++] = i;
                break;
            }
        }
    }
    return cnt;
}

//find position of a station inside a line
//m: map
//line: line index
//st: station index
//return: position in the line, -1 if the station is not on the line
int find_pos(const Map *m, int line, int st)
{
    int j;
    for (j = 0; j < m->lines[line].len; j++) {
        if (m->lines[line].st[j] == st)
            return j;
    }
    return -1;
}

//print whole subway map
//current station = [ ], blocked = (공사), transfer station = *, goal = <도착>
//m: map
//cur: current station index (-1 if no highlight)
void print_map(const Map *m, int cur)
{
    int i, j, st, tmp[MAX_LINE];

    printf("\n========== 노선도 ==========\n");
    for (i = 0; i < m->lineCount; i++) {
        printf("%s%s%s: ", line_color(i), m->lines[i].name, col(C_RESET));
        for (j = 0; j < m->lines[i].len; j++) {
            st = m->lines[i].st[j];
            if (j > 0)
                printf(" - ");
            //mark current station / blocked station / goal station with color
            if (st == cur)
                printf("%s[%s]%s", col(C_CUR), m->stations[st].name, col(C_RESET));
            else if (m->stations[st].blocked)
                printf("%s%s%s", col(C_RED), m->stations[st].name, col(C_RESET));
            else if (st == m->goal)
                printf("%s%s%s", col(C_GREEN), m->stations[st].name, col(C_RESET));
            else
                printf("%s", m->stations[st].name);
            //mark transfer station
            if (lines_of_station(m, st, tmp) > 1)
                printf("*");
            //mark blocked station / goal station
            if (m->stations[st].blocked)
                printf("%s(공사)%s", col(C_RED), col(C_RESET));
            if (st == m->goal)
                printf("%s<도착>%s", col(C_GREEN), col(C_RESET));
        }
        printf("\n");
    }
    printf("(* = 환승역, [ ] = 현재 위치)\n");
    //exception handling: goal not set yet (stage editor)
    if (m->goal >= 0)
        printf("목적지: %s\n", m->stations[m->goal].name);
    printf("============================\n");
}
