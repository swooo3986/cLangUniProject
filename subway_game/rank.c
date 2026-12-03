/* rank.c - 랭킹 파일 처리 */
#include <stdio.h>
#include <string.h>
#include "rank.h"

#define RANK_FILE "rank.txt"
#define MAX_RANK 100

//one rank record
typedef struct {
    char name[32];
    int score;
} Record;

//save record to the end of rank file
//name: player name (no spaces)
//score: total score
void save_rank(const char *name, int score)
{
    FILE *fp = fopen(RANK_FILE, "a");
    //exception handling
    if (fp == NULL) {
        printf("랭킹 파일을 열 수 없습니다.\n");
        return;
    }
    fprintf(fp, "%s %d\n", name, score);
    fclose(fp);
}

//read rank file, sort by score (selection sort) and print TOP 10
void show_rank(void)
{
    Record list[MAX_RANK], tmp;
    int n = 0, i, j;
    FILE *fp = fopen(RANK_FILE, "r");

    //exception handling: no rank file yet
    if (fp == NULL) {
        printf("\n아직 랭킹 기록이 없습니다.\n");
        return;
    }
    //read records (up to MAX_RANK)
    while (n < MAX_RANK && fscanf(fp, "%31s %d", list[n].name, &list[n].score) == 2)
        n++;
    fclose(fp);

    //selection sort: score descending
    for (i = 0; i < n - 1; i++) {
        int max = i;
        for (j = i + 1; j < n; j++) {
            if (list[j].score > list[max].score)
                max = j;
        }
        tmp = list[i];
        list[i] = list[max];
        list[max] = tmp;
    }

    //print TOP 10
    printf("\n===== 랭킹 TOP 10 =====\n");
    for (i = 0; i < n && i < 10; i++)
        printf("%2d위  %-10s %d점\n", i + 1, list[i].name, list[i].score);
    if (n == 0)
        printf("(기록 없음)\n");
}
