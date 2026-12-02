#include "checkpoint.h"
#include "dat.h"
#include "enemy.h"
#include "level.h"
#include "loader.h"
#include "state.h"
#include "timer.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define CHECKPOINT_PATH "HOCUS.CHK"
#define CHECKPOINT_VERSION 1u
#define CHECKPOINT_MAGIC 0x4B434F48u /* HOCK */

enum { MAGIC, VERSION, BYTES, DATA, EPISODE, LEVEL, SKILL, JUMP, CLOCK, CHECKSUM, HEADER_WORDS };
typedef struct {
    uint32_t header[HEADER_WORDS];
    unsigned char payload[];
} Checkpoint;

static Checkpoint *captured;
static Checkpoint *pending;

static uint32_t hash_bytes(uint32_t hash, const void *data, size_t length)
{
    const unsigned char *p = data;
    while (length--) hash = (hash ^ *p++) * 16777619u;
    return hash;
}

static uint32_t checksum(const Checkpoint *cp)
{
    uint32_t hash = hash_bytes(2166136261u, cp->header, CHECKSUM * sizeof(uint32_t));
    return hash_bytes(hash, cp->payload, state_size());
}

void checkpoint_discard_capture(void)
{
    free(captured);
    captured = NULL;
}

void checkpoint_capture(void)
{
    checkpoint_discard_capture();
    captured = malloc(sizeof *captured + state_size());
    if (!captured) return;
    uint32_t *h = captured->header;
    h[MAGIC] = CHECKPOINT_MAGIC;
    h[VERSION] = CHECKPOINT_VERSION;
    h[BYTES] = (uint32_t)state_size();
    h[EPISODE] = (uint32_t)g_episode;
    h[LEVEL] = (uint32_t)g_lv.level_icon;
    h[SKILL] = (uint32_t)g_difficulty;
    h[JUMP] = (uint32_t)state_checkpoint_pack(captured->payload);
    h[CLOCK] = timer_clock();
}

const char *checkpoint_write(void)
{
    const char *error = "CHECKPOINT COULD NOT BE SAVED";
    if (!captured || dat_fingerprint(&captured->header[DATA])) return error;
    captured->header[CHECKSUM] = checksum(captured);
#ifdef _WIN32
    char temp[MAX_PATH];
    if (!GetTempFileNameA(".", "hck", 0, temp)) return error;
#else
    const char *temp = CHECKPOINT_PATH ".tmp";
#endif
    FILE *f = fopen(temp, "wb");
    int saved = 0;
    if (f) {
        saved = fwrite(captured->header, sizeof captured->header, 1, f) == 1 &&
                fwrite(captured->payload, state_size(), 1, f) == 1;
        if (fclose(f)) saved = 0;
    }
#ifdef _WIN32
    if (saved && MoveFileExA(temp, CHECKPOINT_PATH, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
#else
    if (saved && rename(temp, CHECKPOINT_PATH) == 0)
#endif
        return NULL;
    remove(temp);
    return error;
}

const char *checkpoint_queue(void)
{
    checkpoint_discard_pending();
    FILE *f = fopen(CHECKPOINT_PATH, "rb");
    if (!f) return errno == ENOENT ? "NO CHECKPOINT SAVED" : "CHECKPOINT COULD NOT BE OPENED";

    Checkpoint *cp = malloc(sizeof *cp + state_size());
    if (!cp) { fclose(f); return "CHECKPOINT COULD NOT BE LOADED"; }
    uint32_t *h = cp->header;
    uint32_t data_hash;
    int valid = fread(h, sizeof cp->header, 1, f) == 1 &&
                h[MAGIC] == CHECKPOINT_MAGIC && h[VERSION] == CHECKPOINT_VERSION &&
                h[BYTES] == state_size() && h[EPISODE] < 4 && h[LEVEL] < 9 &&
                h[SKILL] < 3 && h[JUMP] <= 2 &&
                fread(cp->payload, state_size(), 1, f) == 1 && fgetc(f) == EOF && !ferror(f) &&
                h[CHECKSUM] == checksum(cp) &&
                !dat_fingerprint(&data_hash) && data_hash == h[DATA];
    fclose(f);
    if (!valid) { free(cp); return "CHECKPOINT DAMAGED OR INCOMPATIBLE"; }
    pending = cp;
    return NULL;
}

int checkpoint_select_level(void)
{
    if (!pending) return 0;
    g_episode = (int16_t)pending->header[EPISODE];
    g_lv.level_icon = (int16_t)pending->header[LEVEL];
    g_difficulty = (int16_t)pending->header[SKILL];
    return 1;
}

void checkpoint_apply(void)
{
    state_checkpoint_restore(pending->payload, (int)pending->header[JUMP]);
    timer_resume(pending->header[CLOCK]);
    checkpoint_discard_pending();
}

void checkpoint_discard_pending(void)
{
    free(pending);
    pending = NULL;
}
