/* main.c - 막차타고 집가기: 지하철 환승 퍼즐 게임 */
#include <stdio.h>
#include <stdlib.h>
#include "map.h"
#include "game.h"
#include "rank.h"

#define STAGE_COUNT 3

//print game rules
static void print_rule(void)
{
    printf("\n----- 게임 방법 -----\n");
    printf("막차가 끊기기 전에 출발역에서 도착역까지 가세요.\n");
    printf("정거장 이동 %d분, 환승 %d분, 힌트 사용 시 %d분이 줄어듭니다.\n",
           MOVE_TIME, TRANSFER_TIME, HINT_TIME);
    printf("공사 중인 역은 지나갈 수 없어서 돌아가야 할 수도 있어요.\n");
    printf("점수 = 남은 시간x10 - 환승x5 - 힌트x10\n");
}

//play all stages in order, then save total score to rank
//m: map (load_lines must be called first)
static void play_game(Map *m)
{
    int i, score, total = 0;
    char file[32], name[32];

    for (i = 1; i <= STAGE_COUNT; i++) {
        //load stage file
        sprintf(file, "stage%d.txt", i);
        //exception handling
        if (!load_stage(m, file)) {
            printf("%s 파일을 읽을 수 없습니다.\n", file);
            return;
        }
        printf("\n######## STAGE %d ########", i);
        //play stage, stop if failed
        if (!play_stage(m, &score)) {
            printf("스테이지 %d에서 게임 오버! 총점: %d점\n", i, total);
            break;
        }
        total += score;
        if (i == STAGE_COUNT)
            printf("\n모든 스테이지를 클리어했습니다!\n");
    }

    //input name and save rank (0 = skip)
    printf("\n최종 점수: %d점\n", total);
    printf("랭킹에 등록할 이름 (공백 없이, 건너뛰려면 0) > ");
    if (scanf("%31s", name) == 1 && name[0] != '0')
        save_rank(name, total);
    while (getchar() != '\n')
        ;   //clear remaining input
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

    //exception handling
    if (!load_lines(&m, "lines.txt")) {
        printf("lines.txt 파일을 읽을 수 없습니다.\n");
        return 1;
    }

    //menu loop
    while (1) {
        printf("\n===== 막차타고 집가기 =====\n");
        printf("1. 게임 시작\n2. 게임 방법\n3. 랭킹 보기\n4. 종료\n> ");
        choice = read_choice();
        if (choice == 1)
            play_game(&m);
        else if (choice == 2)
            print_rule();
        else if (choice == 3)
            show_rank();
        else if (choice == 4)
            break;
        else
            printf("1~4 중에서 골라주세요.\n");
    }
    printf("플레이해 주셔서 감사합니다!\n");
    return 0;
}
