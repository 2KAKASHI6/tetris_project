#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "terminalmode21.h"

#define BOARD_W 20
#define BOARD_H 20
#define NUM_TETROMINOES 7

int board[BOARD_H][BOARD_W];
int bag[NUM_TETROMINOES];
int bag_index = 0;

typedef struct {
    int x;
    int y;
    int shape_index;
    int rot;
} Piece;

int shapes[NUM_TETROMINOES][4][4] = {
    {
        {0,0,0,0},
        {1,1,1,1},
        {0,0,0,0},
        {0,0,0,0}
    },
    {
        {0,1,1,0},
        {0,1,1,0},
        {0,0,0,0},
        {0,0,0,0}
    },
    {
        {0,1,0,0},
        {1,1,1,0},
        {0,0,0,0},
        {0,0,0,0}
    },
    {
        {0,0,1,0},
        {1,1,1,0},
        {0,0,0,0},
        {0,0,0,0}
    },
    {
        {1,0,0,0},
        {1,1,1,0},
        {0,0,0,0},
        {0,0,0,0}
    },
    {
        {0,1,1,0},
        {1,1,0,0},
        {0,0,0,0},
        {0,0,0,0}
    },
    {
        {1,1,0,0},
        {0,1,1,0},
        {0,0,0,0},
        {0,0,0,0}
    }
};

int shape_bg_colors[NUM_TETROMINOES] = {
    CYAN,
    KI,
    PINK,
    MIDORI,
    AO,
    AKA,
    SHIRO
};

void make_bag() {
    int i, j, t;
    for (i = 0; i < NUM_TETROMINOES; i++)
        bag[i] = i;
    for (i = NUM_TETROMINOES - 1; i > 0; i--) {
        j = rand() % (i + 1);
        t = bag[i];
        bag[i] = bag[j];
        bag[j] = t;
    }
    bag_index = 0;
}

int next_from_bag() {
    if (bag_index >= NUM_TETROMINOES)
        make_bag();
    return bag[bag_index++];
}

int shape_cell(int shape_index, int rot, int oy, int ox) {
    int ry = oy;
    int rx = ox;
    if (rot == 1) {
        ry = 3 - ox;
        rx = oy;
    } else if (rot == 2) {
        ry = 3 - oy;
        rx = 3 - ox;
    } else if (rot == 3) {
        ry = ox;
        rx = 3 - oy;
    }
    return shapes[shape_index][ry][rx];
}

void clear_board(void) {
    int y, x;
    for (y = 0; y < BOARD_H; ++y)
        for (x = 0; x < BOARD_W; ++x)
            board[y][x] = 0;
}

int can_place(const Piece *p, int new_x, int new_y, int new_rot) {
    int oy, ox;
    for (oy = 0; oy < 4; ++oy)
        for (ox = 0; ox < 4; ++ox) {
            if (shape_cell(p->shape_index, new_rot, oy, ox) == 0)
                continue;
            int nx = new_x + ox;
            int ny = new_y + oy;
            if (nx < 0 || nx >= BOARD_W || ny < 0 || ny >= BOARD_H)
                return 0;
            if (board[ny][nx] != 0)
                return 0;
        }
    return 1;
}

int can_move(const Piece *p, int dx, int dy) {
    return can_place(p, p->x + dx, p->y + dy, p->rot);
}

void lock_piece(const Piece *p) {
    int oy, ox;
    for (oy = 0; oy < 4; ++oy)
        for (ox = 0; ox < 4; ++ox) {
            if (shape_cell(p->shape_index, p->rot, oy, ox) == 0)
                continue;
            int nx = p->x + ox;
            int ny = p->y + oy;
            if (ny >= 0 && ny < BOARD_H && nx >= 0 && nx < BOARD_W)
                board[ny][nx] = p->shape_index + 1;
        }
}

int clear_lines(void) {
    int y, x, write_y;
    int cleared = 0;
    for (y = BOARD_H - 1; y >= 0; --y) {
        int full = 1;
        for (x = 0; x < BOARD_W; ++x)
            if (board[y][x] == 0) {
                full = 0;
                break;
            }
        if (full) {
            cleared++;
            for (write_y = y; write_y > 0; --write_y)
                for (x = 0; x < BOARD_W; ++x)
                    board[write_y][x] = board[write_y - 1][x];
            for (x = 0; x < BOARD_W; ++x)
                board[0][x] = 0;
            y++;
        }
    }
    return cleared;
}

int current_piece_cell(const Piece *p, int x, int y) {
    int rx = x - p->x;
    int ry = y - p->y;
    if (rx < 0 || rx >= 4 || ry < 0 || ry >= 4)
        return 0;
    if (shape_cell(p->shape_index, p->rot, ry, rx) == 0)
        return 0;
    return p->shape_index + 1;
}

void draw_board(const Piece *cur, int score, int highscore, int level) {
    int y, x;
    led_canvas_clear();
    for (y = 0; y < BOARD_H; ++y)
        for (x = 0; x < BOARD_W; ++x) {
            int id = board[y][x];
            int cid = current_piece_cell(cur, x, y);
            if (cid != 0)
                id = cid;
            if (id == 0)
                continue;
            int color_index = shape_bg_colors[id - 1];
            led_canvas_set_pixel(y, x, (char)color_index, __LINE__);
        }
    led_canvas_display();
    printf("Score:%6d  High:%6d  Lv:%2d  Controls: A/D/S/W, P=pause, Q=quit%c%c",
           score, highscore, level, 0x0A, 0x0D);
}

void spawn_piece(Piece *p) {
    p->shape_index = next_from_bag();
    p->x = BOARD_W / 2 - 2;
    p->y = 0;
    p->rot = 0;
}

void handle_input(Piece *p, int *running, int *paused) {
    while (kbhit()) {
        int ch = getch();
        if (ch == 'q' || ch == 'Q') {
            *running = 0;
            return;
        }
        if (ch == 'p' || ch == 'P') {
            *paused = !*paused;
            continue;
        }
        if (*paused)
            continue;
        if (ch == 'a' || ch == 'A') {
            if (can_move(p, -1, 0))
                p->x--;
        } else if (ch == 'd' || ch == 'D') {
            if (can_move(p, 1, 0))
                p->x++;
        } else if (ch == 's' || ch == 'S') {
            if (can_move(p, 0, 1))
                p->y++;
        } else if (ch == 'w' || ch == 'W') {
            int nr = (p->rot + 1) & 3;
            if (can_place(p, p->x, p->y, nr))
                p->rot = nr;
        }
    }
}

int load_highscore(const char *filename) {
    FILE *f = fopen(filename, "r");
    int hs = 0;
    if (f) {
        if (fscanf(f, "%d", &hs) != 1)
            hs = 0;
        fclose(f);
    }
    return hs;
}

void save_highscore(const char *filename, int hs) {
    FILE *f = fopen(filename, "w");
    if (f) {
        fprintf(f, "%d\n", hs);
        fclose(f);
    }
}

int main(void) {
    Piece cur;
    int running = 1;
    int paused = 0;
    int tick = 0;
    int fall_interval = 10;
    int score = 0;
    int total_cleared = 0;
    int level = 1;
    const char *hs_file = "tetris_highscore.txt";
    int highscore = load_highscore(hs_file);

    set_conio_terminal_mode();
    led_canvas_setsize(BOARD_H, BOARD_W);

    srand((unsigned int)time(NULL));
    make_bag();
    clear_board();
    spawn_piece(&cur);

    while (running) {
        handle_input(&cur, &running, &paused);
        if (!running)
            break;

        if (!paused) {
            if (tick % fall_interval == 0) {
                if (can_move(&cur, 0, 1)) {
                    cur.y++;
                } else {
                    lock_piece(&cur);
                    int cleared = clear_lines();
                    if (cleared > 0) {
                        total_cleared += cleared;
                        score += cleared * cleared * 100;
                        level = 1 + total_cleared / 5;
                        if (fall_interval > 2 && total_cleared % 5 == 0)
                            fall_interval--;
                    }
                    spawn_piece(&cur);
                    if (!can_place(&cur, cur.x, cur.y, cur.rot))
                        running = 0;
                }
            }
        }

        draw_board(&cur, score, highscore, level);
        usleep(40000);
        tick++;
    }

    if (score > highscore) {
        highscore = score;
        save_highscore(hs_file, highscore);
    }

    printf(reset);
    printf("Game Over. Score: %d  High Score: %d%c%c", score, highscore, 0x0A, 0x0D);
    printf("Press Enter to exit...%c%c", 0x0A, 0x0D);
    getchar();
    reset_terminal_mode();
    return 0;
}
