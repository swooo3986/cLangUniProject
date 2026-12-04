/* rank.c - 랭킹 파일 처리 */
#include <stdio.h>
#include <string.h>
#include "rank.h"
#include "color.h"

#define MAX_RANK 100

//one rank record
typedef struct {
    char name[32];
    int score;
} Record;

//read all records from rank file
//file: rank file name
//list: array to store records (size MAX_RANK)
//return: number of records (0 if file does not exist)
static int load_records(const char *file, Record list[])
{
    int n = 0;
    FILE *fp = fopen(file, "r");
    //no file yet -> no record
    if (fp == NULL)
        return 0;
    while (n < MAX_RANK && fscanf(fp, "%31s %d", list[n].name, &list[n].score) == 2)
        n++;
    fclose(fp);
    return n;
}

//save record (same name keeps only the best score)
//file: rank file name
//name: player name (no spaces)
//score: score to save
void save_rank(const char *file, const char *name, int score)
{
    Record list[MAX_RANK];
    int n, i, low;
    FILE *fp;

    n = load_records(file, list);
    //same name already exists -> update only if new score is higher
    for (i = 0; i < n; i++) {
        if (strcmp(list[i].name, name) == 0)
            break;
    }
    if (i < n) {
        if (score <= list[i].score) {
            printf("(%s님의 기존 최고 기록 %d점이 유지됩니다)\n", name, list[i].score);
            return;
        }
        printf("%s최고 기록 갱신! %d점 -> %d점%s\n", col(C_YELLOW), list[i].score, score, col(C_RESET));
        list[i].score = score;
    } else if (n < MAX_RANK) {
        //new name -> add
        strcpy(list[n].name, name);
        list[n].score = score;
        n++;
    } else {
        //file full -> replace the lowest record if new score is higher
        low = 0;
        for (i = 1; i < n; i++) {
            if (list[i].score < list[low].score)
                low = i;
        }
        if (score <= list[low].score)
            return;
        strcpy(list[low].name, name);
        list[low].score = score;
    }

    //rewrite whole file
    fp = fopen(file, "w");
    //exception handling
    if (fp == NULL) {
        printf("랭킹 파일을 열 수 없습니다.\n");
        return;
    }
    for (i = 0; i < n; i++)
        fprintf(fp, "%s %d\n", list[i].name, list[i].score);
    fclose(fp);
}

//read rank file, sort by score (selection sort) and print TOP 10
//same score = same rank
//file: rank file name
//title: title to print
void show_rank(const char *file, const char *title)
{
    Record list[MAX_RANK], tmp;
    int n, i, j, rank = 0;

    n = load_records(file, list);
    //exception handling: no record yet
    if (n == 0) {
        printf("\n%s: 아직 기록이 없습니다.\n", title);
        return;
    }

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

    //print TOP 10 (tie -> same rank)
    printf("\n===== %s TOP 10 =====\n", title);
    for (i = 0; i < n && i < 10; i++) {
        if (i == 0 || list[i].score != list[i - 1].score)
            rank = i + 1;
        printf("%s%2d위  %-10s %d점%s\n", rank <= 3 ? col(C_YELLOW) : "",
               rank, list[i].name, list[i].score, col(C_RESET));
    }
}
