#ifndef SERENETHREE_INTERNAL_CORE_H
#define SERENETHREE_INTERNAL_CORE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ST_CAPACITY 144

typedef struct st_game st_game;
typedef struct { uint8_t color, kind, locked; } st_tile;
typedef struct { int8_t row, column; } st_origin;
typedef struct {
    uint32_t width, score, best, moves, goal_color, goal_progress, goals;
    uint32_t challenge, challenge_progress, challenges, twist, skipped, next_double;
} st_state;
typedef struct {
    st_state state;
    st_tile tiles[ST_CAPACITY];
    uint8_t clearing[ST_CAPACITY];
    st_origin origins[ST_CAPACITY];
    uint32_t multiplier, dot, longest, stage;
} st_frame;

int32_t st_game_create(uint32_t width, uint64_t seed, st_game** out);
int32_t st_game_destroy(st_game* game);
int32_t st_game_reset(st_game* game, uint32_t width, uint64_t seed);
int32_t st_game_snapshot(const st_game* game, st_frame* out);
int32_t st_game_turn(st_game* game, uint32_t a, uint32_t b, uint32_t target, uint32_t* outcome, uint32_t* frames);
int32_t st_game_frame(const st_game* game, uint32_t index, st_frame* out);
int32_t st_game_hint(st_game* game, uint32_t* first, uint32_t* second);
int32_t st_game_drain(st_game* game);
int32_t st_game_save(const st_game* game, uint8_t* buffer, size_t capacity, size_t* size);
int32_t st_game_load(st_game* game, const uint8_t* buffer, size_t size);

#ifdef __cplusplus
}
#endif
#endif
