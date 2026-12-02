/* game.c - 이동, 환승, 힌트, 클리어 판정 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"

#define INF 99999
#define NSTATE (MAX_LINE * MAX_LEN)   /* (노선, 위치) 조합의 최대 개수 */

/* 입력 한 줄을 읽어서 숫자로 바꿈. 숫자가 아니면 -1 */
int read_choice(void)
{
    char buf[64];
    int n;
    if (fgets(buf, sizeof(buf), stdin) == NULL)
        exit(0);   /* 입력이 끝나면(Ctrl+D 등) 프로그램 종료 */
    if (sscanf(buf, "%d", &n) != 1)
        return -1;
    return n;
}

/* 현재 상태에서 도착역까지 가는 최단 시간 구하기 (다익스트라)
   상태 = line * MAX_LEN + pos
   path에 상태 번호를 순서대로 담고 걸리는 시간을 반환, 못 가면 -1 */
static int find_best(const Map *m, int line, int pos, int path[], int *pathLen)
{
    int dist[NSTATE], prev[NSTATE], done[NSTATE];
    int i, j, k, cur, st, next, cost, other[MAX_LINE], cnt, p;
    int best, bestState;

    for (i = 0; i < NSTATE; i++) {
        dist[i] = INF;
        prev[i] = -1;
        done[i] = 0;
    }
    dist[line * MAX_LEN + pos] = 0;

    while (1) {
        /* 아직 확정 안 된 상태 중 거리가 가장 짧은 것 고르기 */
        cur = -1;
        for (i = 0; i < NSTATE; i++) {
            if (!done[i] && dist[i] < INF && (cur == -1 || dist[i] < dist[cur]))
                cur = i;
        }
        if (cur == -1)
            break;
        done[cur] = 1;

        i = cur / MAX_LEN;   /* 노선 */
        j = cur % MAX_LEN;   /* 위치 */
        st = m->lines[i].st[j];

        /* 앞, 뒤로 한 칸 이동 */
        for (k = -1; k <= 1; k += 2) {
            p = j + k;
            if (p < 0 || p >= m->lines[i].len)
                continue;
            if (m->stations[m->lines[i].st[p]].blocked)
                continue;
            next = i * MAX_LEN + p;
            cost = dist[cur] + MOVE_TIME;
            if (cost < dist[next]) {
                dist[next] = cost;
                prev[next] = cur;
            }
        }

        /* 같은 역에서 다른 노선으로 환승 */
        cnt = lines_of_station(m, st, other);
        for (k = 0; k < cnt; k++) {
            if (other[k] == i)
                continue;
            next = other[k] * MAX_LEN + find_pos(m, other[k], st);
            cost = dist[cur] + TRANSFER_TIME;
            if (cost < dist[next]) {
                dist[next] = cost;
                prev[next] = cur;
            }
        }
    }

    /* 도착역에 해당하는 상태 중 가장 빠른 것 */
    best = INF;
    bestState = -1;
    for (i = 0; i < m->lineCount; i++) {
        p = find_pos(m, i, m->goal);
        if (p != -1 && dist[i * MAX_LEN + p] < best) {
            best = dist[i * MAX_LEN + p];
            bestState = i * MAX_LEN + p;
        }
    }
    if (bestState == -1)
        return -1;

    /* 거꾸로 따라가며 경로 복원 후 뒤집기 */
    *pathLen = 0;
    for (cur = bestState; cur != -1; cur = prev[cur])
        path[(*pathLen)++] = cur;
    for (i = 0; i < *pathLen / 2; i++) {
        k = path[i];
        path[i] = path[*pathLen - 1 - i];
        path[*pathLen - 1 - i] = k;
    }
    return best;
}

/* 현재 상태 출력 */
static void print_status(const Map *m, const Player *p)
{
    int cur = m->lines[p->line].st[p->pos];
    int i, tmp[MAX_LINE], cnt;
    const Line *ln = &m->lines[p->line];

    printf("\n[%s] ", ln->name);
    for (i = 0; i < ln->len; i++) {
        if (i > 0)
            printf(" - ");
        if (i == p->pos)
            printf("*%s*", m->stations[ln->st[i]].name);
        else
            printf("%s", m->stations[ln->st[i]].name);
        if (m->stations[ln->st[i]].blocked)
            printf("(공사)");
    }
    printf("\n현재: %s | 남은 시간: %d분 | 환승 %d회", m->stations[cur].name,
           p->timeLeft, p->transfers);
    cnt = lines_of_station(m, cur, tmp);
    if (cnt > 1)
        printf(" | 환승역입니다");
    printf("\n1.앞으로 2.뒤로 3.환승 4.노선도 5.힌트(-%d분) > ", HINT_TIME);
}

/* 환승 처리. 성공하면 1 */
static int do_transfer(const Map *m, Player *p)
{
    int cur = m->lines[p->line].st[p->pos];
    int other[MAX_LINE], cnt, i, sel, n = 0, cand[MAX_LINE];

    cnt = lines_of_station(m, cur, other);
    if (cnt <= 1) {
        printf("여기는 환승역이 아닙니다.\n");
        return 0;
    }
    printf("갈아탈 노선을 고르세요 (%d분 소요)\n", TRANSFER_TIME);
    for (i = 0; i < cnt; i++) {
        if (other[i] == p->line)
            continue;
        cand[n++] = other[i];
        printf("  %d. %s\n", n, m->lines[other[i]].name);
    }
    printf("번호 (0: 취소) > ");
    sel = read_choice();
    if (sel < 1 || sel > n)
        return 0;

    p->line = cand[sel - 1];
    p->pos = find_pos(m, p->line, cur);
    p->timeLeft -= TRANSFER_TIME;
    p->transfers++;
    return 1;
}

/* 한 칸 이동. dir은 +1(앞) / -1(뒤). 성공하면 1 */
static int do_move(const Map *m, Player *p, int dir)
{
    int np = p->pos + dir;
    int st;

    if (np < 0 || np >= m->lines[p->line].len) {
        printf("종점입니다. 더 갈 수 없어요.\n");
        return 0;
    }
    st = m->lines[p->line].st[np];
    if (m->stations[st].blocked) {
        printf("%s역은 공사 중이라 지나갈 수 없습니다!\n", m->stations[st].name);
        return 0;
    }
    p->pos = np;
    p->timeLeft -= MOVE_TIME;
    return 1;
}

/* 힌트: 지금 위치에서 최적 경로의 다음 행동을 알려줌 */
static void show_hint(const Map *m, Player *p)
{
    int path[NSTATE], len, total;
    int a, b;

    p->timeLeft -= HINT_TIME;
    p->hints++;
    total = find_best(m, p->line, p->pos, path, &len);
    if (total < 0) {
        printf("힌트: 도착할 수 있는 길이 없습니다...\n");
        return;
    }
    if (len < 2) {
        printf("힌트: 이미 도착했습니다.\n");
        return;
    }
    a = path[0];
    b = path[1];
    if (a / MAX_LEN != b / MAX_LEN) {
        printf("힌트: 여기서 %s으로 환승하세요. (이후 최소 %d분)\n",
               m->lines[b / MAX_LEN].name, total);
    } else {
        printf("힌트: %s쪽(%s)으로 가세요. (이후 최소 %d분)\n",
               (b % MAX_LEN > a % MAX_LEN) ? "앞" : "뒤",
               m->stations[m->lines[b / MAX_LEN].st[b % MAX_LEN]].name, total);
    }
}

int play_stage(Map *m, int *score)
{
    Player p;
    int lineList[MAX_LINE];
    int choice, ok, cur;
    int path[NSTATE], len, bestTotal;

    /* 출발역을 지나는 첫 번째 노선에서 시작 */
    lines_of_station(m, m->start, lineList);
    p.line = lineList[0];
    p.pos = find_pos(m, p.line, m->start);
    p.timeLeft = m->timeLimit;
    p.transfers = 0;
    p.hints = 0;

    bestTotal = find_best(m, p.line, p.pos, path, &len);

    printf("\n막차까지 %d분! %s역 -> %s역\n", m->timeLimit,
           m->stations[m->start].name, m->stations[m->goal].name);
    printf("(이동 %d분 / 환승 %d분)\n", MOVE_TIME, TRANSFER_TIME);
    print_map(m, m->stations[m->start].blocked ? -1 : m->start);

    while (1) {
        print_status(m, &p);
        choice = read_choice();
        ok = 0;

        if (choice == 1)
            ok = do_move(m, &p, 1);
        else if (choice == 2)
            ok = do_move(m, &p, -1);
        else if (choice == 3)
            ok = do_transfer(m, &p);
        else if (choice == 4)
            print_map(m, m->lines[p.line].st[p.pos]);
        else if (choice == 5) {
            show_hint(m, &p);
            ok = 1;
        } else
            printf("1~5 중에서 골라주세요.\n");

        if (!ok)
            continue;   /* 시간이 안 쓰인 행동이면 판정 건너뜀 */

        cur = m->lines[p.line].st[p.pos];
        if (p.timeLeft < 0) {
            printf("\n막차를 놓쳤습니다... (시간 초과)\n");
            return 0;
        }
        if (cur == m->goal) {
            *score = p.timeLeft * 10 - p.transfers * 5 - p.hints * 10;
            if (*score < 0)
                *score = 0;
            printf("\n*** %s역 도착! 클리어! ***\n", m->stations[cur].name);
            printf("소요 시간 %d분 (최적 %d분), 환승 %d회, 힌트 %d회\n",
                   m->timeLimit - p.timeLeft, bestTotal, p.transfers, p.hints);
            printf("이번 스테이지 점수: %d점\n", *score);
            return 1;
        }
        if (p.timeLeft == 0) {
            printf("\n막차가 끊겼습니다... (도착 못함)\n");
            return 0;
        }
    }
}
