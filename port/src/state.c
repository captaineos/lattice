/* state.c - whole-game-state save / restore (see state.h).
 * The list below is every writable variable of the game modules, from `nm` on their objects (2026-11-21):
 * add a line here whenever a game module gains a global or static that the game changes while playing.
 * Not saved on purpose: hook / callback pointers, the DAT file handle, the timer (run-ahead never waits),
 * load-time constants that never change during a level (sprite streams, key names), and the platform layer. */
#include "state.h"
#include "camera.h"
#include "effects.h"
#include "enemy.h"
#include "frame.h"
#include "input.h"
#include "level.h"
#include "loader.h"
#include "loop.h"
#include "map.h"
#include "player.h"
#include "sprite.h"
#include "stars.h"
#include "ui.h"
#include <string.h>

typedef struct { void *p; size_t n; } Region;
#define MAX_REGIONS 96
static Region s_reg[MAX_REGIONS];
static int s_nreg;
static size_t s_total;

static void add(void *p, size_t n) { if (s_nreg < MAX_REGIONS) { s_reg[s_nreg].p = p; s_reg[s_nreg].n = n; s_nreg++; s_total += n; } }
#define ADD(x) add(&(x), sizeof(x))

static void init(void)
{
    if (s_nreg) return;
    ADD(g_cam); ADD(g_view_ext);
    ADD(g_fx);
    ADD(g_en); ADD(g_shots); ADD(g_enemy_sound_deadline); ADD(g_boss_phase); ADD(g_kills); ADD(g_enemy_fire_chance); ADD(g_difficulty);
    ADD(g_mv); ADD(g_joy); ADD(g_frame); ADD(g_shot_block_tile); ADD(g_demo_playback);
    ADD(g_in);
    ADD(g_spawn_groups); ADD(g_levers); ADD(g_doors1); ADD(g_doors2); ADD(g_lv); ADD(g_teleporters); ADD(g_tile_items); ADD(g_hints);
    ADD(g_demo_buf); ADD(g_demo_len); ADD(g_enemies_total); ADD(g_sprite_ids); ADD(g_episode);
    ADD(g_score_saved); ADD(g_music_on); ADD(g_sound_on);
    ADD(g_map); ADD(g_map_view_rng);
    ADD(g_proj); ADD(g_player);
    ADD(g_spr);
    ADD(g_star_ang); ADD(g_star_rad); ADD(g_star_br); ADD(g_star_spd); ADD(g_star_spd2);
    ADD(g_exit_clock);
    rng_state(add); loader_state(add); video_state(add); vga_state(add);
}

size_t state_size(void) { init(); return s_total; }
void state_save(void *buf)
{
    init();
    uint8_t *o = buf;
    for (int i = 0; i < s_nreg; i++) { memcpy(o, s_reg[i].p, s_reg[i].n); o += s_reg[i].n; }
}
void state_restore(const void *buf)
{
    init();
    const uint8_t *o = buf;
    for (int i = 0; i < s_nreg; i++) { memcpy(s_reg[i].p, o, s_reg[i].n); o += s_reg[i].n; }
}

/* Disk checkpoints omit addresses that only make sense in the saving process. */
static void clear_saved_region(uint8_t *buf, const void *region, size_t offset, size_t length)
{
    for (int i = 0; i < s_nreg; i++) {
        if (s_reg[i].p == region) {
            memset(buf + offset, 0, length);
            return;
        }
        buf += s_reg[i].n;
    }
}

#define CLEAR_FIELD(buf, region, type, field) \
    clear_saved_region(buf, &region, offsetof(type, field), sizeof region.field)

int state_checkpoint_pack(void *buf)
{
    state_save(buf);
    CLEAR_FIELD(buf, g_map, MapState, dyn);
    CLEAR_FIELD(buf, g_map, MapState, alt);
    CLEAR_FIELD(buf, g_map, MapState, fg);
    CLEAR_FIELD(buf, g_map, MapState, bg);
    CLEAR_FIELD(buf, g_map, MapState, anim);
    CLEAR_FIELD(buf, g_spr, SpriteState, stream);
    CLEAR_FIELD(buf, g_mv, MoveState, jump_tab);
    if (g_mv.jump_tab == g_jump_tab_power) return 2;
    return g_mv.jump_tab == g_jump_tab_normal;
}

void state_checkpoint_restore(const void *buf, int jump)
{
    MapState loaded_map = g_map;
    const uint8_t *loaded_streams[SPR_SHEETS];
    memcpy(loaded_streams, g_spr.stream, sizeof loaded_streams);
    InputState input = g_in;
    Joy joystick = g_joy;
    int16_t music = g_music_on, sound = g_sound_on;
    state_restore(buf);
    g_map.dyn = loaded_map.dyn;
    g_map.alt = loaded_map.alt;
    g_map.fg = loaded_map.fg;
    g_map.bg = loaded_map.bg;
    g_map.anim = loaded_map.anim;
    memcpy(g_spr.stream, loaded_streams, sizeof loaded_streams);
    enemy_discard_invalid();
    g_mv.jump_tab = jump == 2 ? g_jump_tab_power : jump == 1 ? g_jump_tab_normal : NULL;
    g_music_on = music;
    g_sound_on = sound;
    g_in = input;
    g_joy = joystick;
    input_reset();
}
