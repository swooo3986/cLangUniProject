/* main.c - 막차타고 집가기: 지하철 환승 퍼즐 게임 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "map.h"
#include "game.h"
#include "rank.h"
#include "editor.h"
#include "color.h"

#define MAX_STAGE 20             /* stage1.txt ~ stage20.txt */
#define SAVE_FILE "save.txt"     /* 진행 상황과 설정 */

static int g_stageCount;         /* 실제로 있는 스테이지 파일 수 */
static int g_cleared;            /* 깬 스테이지 중 가장 높은 번호 */
static char g_name[32];          /* 플레이어 이름 ("" = 기록 안 함) */

//count stage files: stage1.txt, stage2.txt, ... until a file is missing
//return: number of stages
static int count_stages(void)
{
    char file[32];
    int i;
    FILE *fp;
    for (i = 1; i <= MAX_STAGE; i++) {
        sprintf(file, "stage%d.txt", i);
        fp = fopen(file, "r");
        if (fp == NULL)
            break;
        fclose(fp);
    }
    return i - 1;
}

//load progress and settings from save file ("cleared 2" / "color 1")
//no file -> default values
static void load_save(void)
{
    FILE *fp = fopen(SAVE_FILE, "r");
    char key[16];
    int val;

    g_cleared = 0;
    //no save file yet -> keep default
    if (fp == NULL)
        return;
    while (fscanf(fp, "%15s %d", key, &val) == 2) {
        if (strcmp(key, "cleared") == 0)
            g_cleared = val;
        else if (strcmp(key, "color") == 0)
            g_color = val ? 1 : 0;
    }
    fclose(fp);
}

//write progress and settings to save file
static void write_save(void)
{
    FILE *fp = fopen(SAVE_FILE, "w");
    //exception handling
    if (fp == NULL) {
        printf("진행 상황을 저장할 수 없습니다.\n");
        return;
    }
    fprintf(fp, "cleared %d\ncolor %d\n", g_cleared, g_color);
    fclose(fp);
}

//print game rules
static void print_rule(void)
{
    printf("\n----- 게임 방법 -----\n");
    printf("막차가 끊기기 전에 출발역에서 도착역까지 가세요.\n");
    printf("정거장 이동 %d분, 환승 %d분, 힌트 사용 시 %d분이 줄어듭니다.\n",
           MOVE_TIME, TRANSFER_TIME, HINT_TIME);
    printf("되돌리기를 쓰면 한 걸음 전으로 돌아가고 %d분 패널티를 받습니다.\n", UNDO_TIME);
    printf("공사 중인 역은 지나갈 수 없어서 돌아가야 할 수도 있어요.\n");
    printf("점수 = 남은 시간x10 - 환승x5 - 힌트x10\n");
    printf("클리어하면 내 경로와 최적 경로를 비교해서 별점(★)을 줍니다.\n");
    printf("깬 스테이지는 저장되어 '스테이지 선택'에서 이어서 할 수 있어요.\n");
}

//ask player name for ranking (Enter keeps current name, 0 = no record)
static void ask_name(void)
{
    char buf[64], name[32];

    if (g_name[0] != '\0')
        printf("이름 (Enter: %s 유지, 0: 기록 안 함) > ", g_name);
    else
        printf("랭킹에 남길 이름 (공백 없이, 0: 기록 안 함) > ");
    //Enter only -> keep current name
    if (read_text(buf, sizeof(buf)) == 0)
        return;
    //take first word only (no spaces in rank file)
    if (sscanf(buf, "%31s", name) != 1 || strcmp(name, "0") == 0)
        g_name[0] = '\0';
    else
        strcpy(g_name, name);
}

//play stages from 'from' to the last stage
//m: map (load_lines must be called first)
//from: first stage number
//ranked: 1 = save total score to overall rank (only when started from stage 1)
static void play_from(Map *m, int from, int ranked)
{
    int i, score, total = 0, played = 0;
    char file[32];

    ask_name();
    for (i = from; i <= g_stageCount; i++) {
        //load stage file
        sprintf(file, "stage%d.txt", i);
        //exception handling
        if (!load_stage(m, file)) {
            printf("%s 파일을 읽을 수 없습니다.\n", file);
            return;
        }
        printf("\n######## STAGE %d / %d ########", i, g_stageCount);
        //play stage, stop if failed
        if (!play_stage(m, &score)) {
            printf("스테이지 %d에서 게임 오버! 총점: %d점\n", i, total);
            break;
        }
        total += score;
        played++;

        //save stage rank and progress
        if (g_name[0] != '\0') {
            sprintf(file, "rank_stage%d.txt", i);
            save_rank(file, g_name, score);
        }
        if (i > g_cleared) {
            g_cleared = i;
            write_save();
        }

        if (i == g_stageCount) {
            printf("\n%s모든 스테이지를 클리어했습니다!%s\n", col(C_GREEN), col(C_RESET));
        } else {
            printf("\nEnter를 누르면 다음 스테이지로... (0: 그만하기) > ");
            if (read_choice() == 0)
                break;
        }
    }

    printf("\n최종 점수: %d점 (%d개 스테이지 클리어)\n", total, played);
    //overall rank only for a run started from stage 1
    if (ranked && g_name[0] != '\0')
        save_rank(RANK_FILE, g_name, total);
    else if (!ranked)
        printf("(스테이지 선택 모드는 스테이지별 랭킹에만 기록됩니다)\n");
}

//show unlocked stages and play from the chosen one
//m: map
static void select_stage(Map *m)
{
    int i, sel;

    printf("\n----- 스테이지 선택 -----\n");
    for (i = 1; i <= g_stageCount; i++) {
        if (i <= g_cleared)
            printf("%d. 스테이지 %d %s(클리어)%s\n", i, i, col(C_GREEN), col(C_RESET));
        else if (i == g_cleared + 1)
            printf("%d. 스테이지 %d (도전 가능)\n", i, i);
        else
            printf("%d. 스테이지 %d %s(잠김)%s\n", i, i, col(C_RED), col(C_RESET));
    }
    printf("번호 (0: 취소) > ");
    sel = read_choice();
    if (sel == 0)
        return;
    //exception handling: out of range / locked stage
    if (sel < 1 || sel > g_stageCount) {
        printf("1~%d 중에서 골라주세요.\n", g_stageCount);
        return;
    }
    if (sel > g_cleared + 1) {
        printf("아직 잠긴 스테이지입니다. 스테이지 %d를 먼저 깨세요.\n", g_cleared + 1);
        return;
    }
    play_from(m, sel, 0);
}

//choose which ranking to see (overall or each stage)
static void rank_menu(void)
{
    int sel;
    char file[32], title[32];

    printf("\n0. 전체 랭킹 / 1~%d. 스테이지별 랭킹 > ", g_stageCount);
    sel = read_choice();
    if (sel == 0) {
        show_rank(RANK_FILE, "전체 랭킹");
    } else if (sel >= 1 && sel <= g_stageCount) {
        sprintf(file, "rank_stage%d.txt", sel);
        sprintf(title, "스테이지 %d 랭킹", sel);
        show_rank(file, title);
    } else {
        printf("0~%d 중에서 골라주세요.\n", g_stageCount);
    }
}

//create a new stage file after the last stage
//m: map
static void editor_menu(Map *m)
{
    char file[32];
    //exception handling: too many stages
    if (g_stageCount >= MAX_STAGE) {
        printf("스테이지는 최대 %d개까지 만들 수 있습니다.\n", MAX_STAGE);
        return;
    }
    sprintf(file, "stage%d.txt", g_stageCount + 1);
    if (make_stage(m, file))
        g_stageCount = count_stages();
}

//main: load lines, show menu loop
//return: 0 if normal exit, 1 if lines.txt load failed
int main(void)
{
    Map m;
    int choice;

#ifdef _WIN32
    system("chcp 65001 > nul");   //set console to UTF-8 so Korean is not broken
#endif
    load_save();
    color_init();

    //exception handling
    if (!load_lines(&m, "lines.txt")) {
        printf("lines.txt 파일을 읽을 수 없습니다.\n");
        return 1;
    }
    g_stageCount = count_stages();
    //exception handling: no stage file
    if (g_stageCount == 0) {
        printf("stage1.txt 파일이 없습니다.\n");
        return 1;
    }

    //menu loop
    while (1) {
        printf("\n%s===== 막차타고 집가기 =====%s\n", col(C_YELLOW), col(C_RESET));
        printf("진행: %d / %d 스테이지 클리어\n", g_cleared > g_stageCount ? g_stageCount : g_cleared,
               g_stageCount);
        printf("1. 게임 시작 (처음부터)\n2. 스테이지 선택 / 이어하기\n3. 게임 방법\n");
        printf("4. 랭킹 보기\n5. 스테이지 만들기\n6. 색상 %s\n7. 종료\n> ",
               g_color ? "끄기" : "켜기");
        choice = read_choice();
        if (choice == 1)
            play_from(&m, 1, 1);
        else if (choice == 2)
            select_stage(&m);
        else if (choice == 3)
            print_rule();
        else if (choice == 4)
            rank_menu();
        else if (choice == 5)
            editor_menu(&m);
        else if (choice == 6) {
            g_color = !g_color;
            write_save();
            printf("색상을 %s습니다.\n", g_color ? "켰" : "껐");
        } else if (choice == 7)
            break;
        else
            printf("1~7 중에서 골라주세요.\n");
    }
    printf("플레이해 주셔서 감사합니다!\n");
    return 0;
}
