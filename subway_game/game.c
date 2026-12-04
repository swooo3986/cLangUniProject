/* game.c - 이동, 환승, 힌트, 클리어 판정 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "color.h"

#define INF 99999

//read one line from keyboard and convert to number
//return: input number, -1 if input is not a number
int read_choice(void)
{
    char buf[64];
    int n;
    //exception handling: end of input (Ctrl+D / Ctrl+Z) -> exit program
    if (fgets(buf, sizeof(buf), stdin) == NULL)
        exit(0);
    //exception handling: not a number
    if (sscanf(buf, "%d", &n) != 1)
        return -1;
    return n;
}

//read one line of text from keyboard (newline removed)
//buf: buffer to store text
//size: buffer size
//return: length of text
int read_text(char *buf, int size)
{
    int len;
    //exception handling: end of input -> exit program
    if (fgets(buf, size, stdin) == NULL)
        exit(0);
    //remove newline (\n, and \r on Windows)
    len = (int)strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
        buf[--len] = '\0';
    return len;
}

//find shortest time from current state to goal (Dijkstra)
//state number = line * MAX_LEN + pos
//move edge = MOVE_TIME, transfer edge = TRANSFER_TIME, blocked stations are skipped
//m: map
//line: current line index
//pos: current position in the line
//path: array to store state numbers of the best route (size NSTATE)
//pathLen: length of path
//return: shortest time to goal, -1 if goal is unreachable
int find_best(const Map *m, int line, int pos, int path[], int *pathLen)
{
    int dist[NSTATE], prev[NSTATE], done[NSTATE];
    int i, j, k, cur, st, next, cost, other[MAX_LINE], cnt, p;
    int best, bestState;

    //initialize distance table
    for (i = 0; i < NSTATE; i++) {
        dist[i] = INF;
        prev[i] = -1;
        done[i] = 0;
    }
    dist[line * MAX_LEN + pos] = 0;

    while (1) {
        //pick the closest state not yet finalized
        cur = -1;
        for (i = 0; i < NSTATE; i++) {
            if (!done[i] && dist[i] < INF && (cur == -1 || dist[i] < dist[cur]))
                cur = i;
        }
        //no more reachable state -> finish
        if (cur == -1)
            break;
        done[cur] = 1;

        i = cur / MAX_LEN;   //line
        j = cur % MAX_LEN;   //position
        st = m->lines[i].st[j];

        //move one stop forward / backward
        for (k = -1; k <= 1; k += 2) {
            p = j + k;
            //out of line range
            if (p < 0 || p >= m->lines[i].len)
                continue;
            //blocked station cannot be passed
            if (m->stations[m->lines[i].st[p]].blocked)
                continue;
            next = i * MAX_LEN + p;
            cost = dist[cur] + MOVE_TIME;
            if (cost < dist[next]) {
                dist[next] = cost;
                prev[next] = cur;
            }
        }

        //transfer to another line at the same station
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

    //goal can be on several lines -> pick the fastest one
    best = INF;
    bestState = -1;
    for (i = 0; i < m->lineCount; i++) {
        p = find_pos(m, i, m->goal);
        if (p != -1 && dist[i * MAX_LEN + p] < best) {
            best = dist[i * MAX_LEN + p];
            bestState = i * MAX_LEN + p;
        }
    }
    //exception handling: goal unreachable
    if (bestState == -1)
        return -1;

    //restore path backward using prev[], then reverse it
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

//print current line, position, time left and action menu
//m: map
//p: player
static void print_status(const Map *m, const Player *p)
{
    int cur = m->lines[p->line].st[p->pos];
    int i, tmp[MAX_LINE], cnt;
    const Line *ln = &m->lines[p->line];

    //print current line with current station highlighted
    printf("\n[%s%s%s] ", line_color(p->line), ln->name, col(C_RESET));
    for (i = 0; i < ln->len; i++) {
        if (i > 0)
            printf(" - ");
        if (i == p->pos)
            printf("%s*%s*%s", col(C_CUR), m->stations[ln->st[i]].name, col(C_RESET));
        else if (ln->st[i] == m->goal)
            printf("%s%s%s", col(C_GREEN), m->stations[ln->st[i]].name, col(C_RESET));
        else
            printf("%s", m->stations[ln->st[i]].name);
        if (m->stations[ln->st[i]].blocked)
            printf("%s(공사)%s", col(C_RED), col(C_RESET));
    }
    //remaining time turns red when it is almost over
    printf("\n현재: %s | 남은 시간: %s%d분%s | 환승 %d회", m->stations[cur].name,
           p->timeLeft <= 6 ? col(C_RED) : "", p->timeLeft, col(C_RESET), p->transfers);
    //notice if current station is a transfer station
    cnt = lines_of_station(m, cur, tmp);
    if (cnt > 1)
        printf(" | 환승역입니다");
    printf("\n1.앞으로 2.뒤로 3.환승 4.노선도 5.힌트(-%d분) 6.되돌리기(-%d분) > ",
           HINT_TIME, UNDO_TIME);
}

//print route as "[A선] 청솔 → 한빛 → 중앙 ⇒ [B선] 중앙 → 호수"
//m: map
//states: state numbers (line * MAX_LEN + pos) in order
//n: number of states
static void print_route(const Map *m, const int states[], int n)
{
    int k, line, st, prevLine = -1;

    for (k = 0; k < n; k++) {
        line = states[k] / MAX_LEN;
        st = m->lines[line].st[states[k] % MAX_LEN];
        //line changed (or first station) -> print line name
        if (line != prevLine) {
            if (k > 0)
                printf(" ⇒ ");
            printf("[%s%s%s] ", line_color(line), m->lines[line].name, col(C_RESET));
        } else {
            printf(" → ");
        }
        printf("%s", m->stations[st].name);
        prevLine = line;
    }
    printf("\n");
}

//transfer to another line at current station (costs TRANSFER_TIME)
//m: map
//p: player
//return: 1 if transferred, 0 if not a transfer station or canceled
static int do_transfer(const Map *m, Player *p)
{
    int cur = m->lines[p->line].st[p->pos];
    int other[MAX_LINE], cnt, i, sel, n = 0, cand[MAX_LINE];

    cnt = lines_of_station(m, cur, other);
    //exception handling: not a transfer station
    if (cnt <= 1) {
        printf("여기는 환승역이 아닙니다.\n");
        return 0;
    }
    //list candidate lines except current line
    printf("갈아탈 노선을 고르세요 (%d분 소요)\n", TRANSFER_TIME);
    for (i = 0; i < cnt; i++) {
        if (other[i] == p->line)
            continue;
        cand[n++] = other[i];
        printf("  %d. %s\n", n, m->lines[other[i]].name);
    }
    printf("번호 (0: 취소) > ");
    sel = read_choice();
    //exception handling: canceled or wrong number
    if (sel < 1 || sel > n)
        return 0;

    //change line and find same station's position in new line
    p->line = cand[sel - 1];
    p->pos = find_pos(m, p->line, cur);
    p->timeLeft -= TRANSFER_TIME;
    p->transfers++;
    return 1;
}

//move one stop (costs MOVE_TIME)
//m: map
//p: player
//dir: +1 forward, -1 backward
//return: 1 if moved, 0 if end of line or blocked
static int do_move(const Map *m, Player *p, int dir)
{
    int np = p->pos + dir;
    int st;

    //exception handling: end of line
    if (np < 0 || np >= m->lines[p->line].len) {
        printf("종점입니다. 더 갈 수 없어요.\n");
        return 0;
    }
    st = m->lines[p->line].st[np];
    //exception handling: blocked station
    if (m->stations[st].blocked) {
        printf("%s역은 공사 중이라 지나갈 수 없습니다!\n", m->stations[st].name);
        return 0;
    }
    p->pos = np;
    p->timeLeft -= MOVE_TIME;
    return 1;
}

//show hint: next action of the best route from current position (costs HINT_TIME)
//m: map
//p: player
static void show_hint(const Map *m, Player *p)
{
    int path[NSTATE], len, total;
    int a, b;

    p->timeLeft -= HINT_TIME;
    p->hints++;
    total = find_best(m, p->line, p->pos, path, &len);
    //exception handling: no route
    if (total < 0) {
        printf("힌트: 도착할 수 있는 길이 없습니다...\n");
        return;
    }
    if (len < 2) {
        printf("힌트: 이미 도착했습니다.\n");
        return;
    }
    //compare first two states: line changed = transfer, else move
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

//undo last move/transfer using history stack (costs UNDO_TIME)
//p: player
//hist: history stack
//top: number of steps in stack
//return: 1 if undone, 0 if nothing to undo
static int do_undo(Player *p, Step hist[], int *top)
{
    Step s;
    //exception handling: empty stack
    if (*top == 0) {
        printf("되돌릴 행동이 없습니다.\n");
        return 0;
    }
    //pop last step and restore state (time used by that step comes back)
    s = hist[--(*top)];
    p->line = s.line;
    p->pos = s.pos;
    p->timeLeft += s.cost - UNDO_TIME;
    if (s.transfer)
        p->transfers--;
    p->undos++;
    printf("한 걸음 되돌렸습니다. (%d분 패널티)\n", UNDO_TIME);
    return 1;
}

//print my route and the best route
//m: map
//p: player (current state = last station of my route)
//hist: history stack
//top: number of steps
//best: best route states
//bestLen: length of best route
static void print_compare(const Map *m, const Player *p, const Step hist[], int top,
                          const int best[], int bestLen)
{
    int mine[MAX_HISTORY + 1], i;
    //my route = states before each step + current state
    for (i = 0; i < top; i++)
        mine[i] = hist[i].line * MAX_LEN + hist[i].pos;
    mine[top] = p->line * MAX_LEN + p->pos;

    printf("내 경로  : ");
    print_route(m, mine, top + 1);
    printf("최적 경로: ");
    print_route(m, best, bestLen);
}

//play one stage until clear or game over
//score = timeLeft*10 - transfers*5 - hints*10 (min 0)
//m: map (load_stage must be called first)
//score: stage score is stored here when cleared
//return: 1 if cleared, 0 if failed
int play_stage(Map *m, int *score)
{
    Player p, before;
    Step hist[MAX_HISTORY];   //undo stack (also my route record)
    int top = 0;
    int lineList[MAX_LINE];
    int choice, ok, cur, used;
    int path[NSTATE], len, bestTotal;

    //start on the first line passing through start station
    //exception handling: start station is not on any line
    if (lines_of_station(m, m->start, lineList) == 0) {
        printf("Error: Start station is not on any line\n");
        return 0;
    }
    p.line = lineList[0];
    p.pos = find_pos(m, p.line, m->start);
    p.timeLeft = m->timeLimit;
    p.transfers = 0;
    p.hints = 0;
    p.undos = 0;

    //best time and route (shown after clear / fail)
    bestTotal = find_best(m, p.line, p.pos, path, &len);

    printf("\n막차까지 %d분! %s역 -> %s역\n", m->timeLimit,
           m->stations[m->start].name, m->stations[m->goal].name);
    printf("(이동 %d분 / 환승 %d분)\n", MOVE_TIME, TRANSFER_TIME);
    print_map(m, m->stations[m->start].blocked ? -1 : m->start);

    while (1) {
        print_status(m, &p);
        choice = read_choice();
        ok = 0;
        before = p;   //state before action (pushed to stack if action succeeds)

        //exception handling: history full -> only undo/hint/map allowed
        if (choice >= 1 && choice <= 3 && top >= MAX_HISTORY) {
            printf("기록이 가득 찼습니다. 되돌리기(6)를 사용하세요.\n");
            continue;
        }

        //handle action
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
        } else if (choice == 6)
            do_undo(&p, hist, &top);   //time comes back -> no judgement needed
        else
            printf("1~6 중에서 골라주세요.\n");

        if (!ok)
            continue;   //no time used -> skip judgement

        //push move/transfer to history stack (hint cannot be undone)
        if (choice >= 1 && choice <= 3) {
            hist[top].line = before.line;
            hist[top].pos = before.pos;
            hist[top].cost = before.timeLeft - p.timeLeft;
            hist[top].transfer = (choice == 3);
            top++;
        }

        //judgement: time over -> fail, goal -> clear, time 0 before goal -> fail
        cur = m->lines[p.line].st[p.pos];
        if (p.timeLeft < 0 || (p.timeLeft == 0 && cur != m->goal)) {
            printf("\n%s막차를 놓쳤습니다... (시간 초과)%s\n", col(C_RED), col(C_RESET));
            //show the answer
            if (bestTotal >= 0) {
                printf("이렇게 가면 %d분 만에 도착할 수 있었어요:\n  ", bestTotal);
                print_route(m, path, len);
            }
            return 0;
        }
        if (cur == m->goal) {
            //calculate score
            *score = p.timeLeft * 10 - p.transfers * 5 - p.hints * 10;
            if (*score < 0)
                *score = 0;
            used = m->timeLimit - p.timeLeft;

            printf("\n%s*** %s역 도착! 클리어! ***%s\n", col(C_GREEN),
                   m->stations[cur].name, col(C_RESET));
            print_compare(m, &p, hist, top, path, len);
            printf("소요 시간 %d분 (최적 %d분), 환승 %d회, 힌트 %d회, 되돌리기 %d회\n",
                   used, bestTotal, p.transfers, p.hints, p.undos);
            //stars: compare used time with best time
            printf("평가: %s", col(C_YELLOW));
            if (used <= bestTotal)
                printf("★★★ 완벽한 최단 경로!");
            else if (used - bestTotal <= 5)
                printf("★★☆ 거의 최단이에요");
            else
                printf("★☆☆ 조금 돌아왔어요");
            printf("%s\n", col(C_RESET));
            printf("이번 스테이지 점수: %d점\n", *score);
            return 1;
        }
    }
}
