#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "layout.h"
#include "score.h"

#define SCORE_MAX      999999
#define MULTIPLIER_MAX 5
#define KILLS_PER_STEP 2 // of the multiplier

int rename(const char *from, const char *to); // stdio.h brings in a lot more

static uint32_t score, high_score, saved_score;
static uint8_t multiplier, kills_unhurt;
static uint16_t kills[ENEMY_TYPES];

void score_reset(void)
{
    score = 0;
    score_reset_multiplier();
    score_reset_kills();
}

void score_add(uint32_t points)
{
    score += points;
    if (score > SCORE_MAX)
        score = SCORE_MAX;
    if (score > high_score)
        high_score = score;
}

uint8_t score_for_enemy(uint8_t type)
{
    static const uint8_t points[ENEMY_TYPES] = {10, 15, 20, 25, 30, 35, 100};
    return points[type];
}

void score_kill(uint8_t type)
{
    kills[type]++;
    score_add((uint16_t)score_for_enemy(type) * multiplier);

    if (++kills_unhurt == KILLS_PER_STEP) {
        kills_unhurt = 0;
        if (multiplier < MULTIPLIER_MAX)
            multiplier++;
    }
}

uint16_t score_kills(uint8_t type)
{
    return kills[type];
}

void score_reset_kills(void)
{
    memset(kills, 0, sizeof(kills));
}

uint8_t score_multiplier(void)
{
    return multiplier;
}

void score_reset_multiplier(void)
{
    multiplier = 1;
    kills_unhurt = 0;
}

uint32_t score_get(void)
{
    return score;
}

// ---- The high score ----
//
// SAVE: is a drive of the ROM's own, on the Picocomputer, in the emulator and
// in the browser. The new file only takes the old one's place once it's
// complete, so pulling the plug at any moment leaves one good file.
#define SAVE_FILE "SAVE:highscore"
#define SAVE_NEW  "SAVE:highscore.new"

uint32_t score_high(void)
{
    return high_score;
}

void score_load(void)
{
    int fd = open(SAVE_FILE, O_RDONLY);
    if (fd < 0)
        fd = open(SAVE_NEW, O_RDONLY);
    if (fd < 0)
        return; // never saved
    if (read(fd, &high_score, sizeof(high_score)) != sizeof(high_score) || high_score > SCORE_MAX)
        high_score = 0;
    close(fd);
    saved_score = high_score;
}

bool score_save(void)
{
    if (high_score == saved_score)
        return true;
    int fd = open(SAVE_NEW, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0)
        return false;
    bool written = write(fd, &high_score, sizeof(high_score)) == sizeof(high_score) && syncfs(fd) >= 0;
    if (close(fd) < 0 || !written || rename(SAVE_NEW, SAVE_FILE) < 0)
        return false;
    saved_score = high_score;
    return true;
}
