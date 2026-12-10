#ifndef SERENETHREE_C_H
#define SERENETHREE_C_H

/* Serene Three C ABI. Strings are UTF-8. Every function returns a status and never throws. */

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#if defined(SERENETHREE_C_BUILD)
#define SERENETHREE_API __declspec(dllexport)
#else
#define SERENETHREE_API __declspec(dllimport)
#endif
#define SERENETHREE_CALL __cdecl
#else
#define SERENETHREE_API __attribute__((visibility("default")))
#define SERENETHREE_CALL
#endif

#ifdef __cplusplus
#define SERENETHREE_NOEXCEPT noexcept
extern "C" {
#else
#define SERENETHREE_NOEXCEPT
#endif

/* Status codes never change meaning. */
typedef int32_t serenethree_status;
enum {
    SERENETHREE_OK = 0,
    SERENETHREE_INVALID_ARGUMENT = 1,
    SERENETHREE_BUFFER_TOO_SMALL = 2,
    SERENETHREE_INTERNAL_ERROR = 3
};

/* Increases with every incompatible change to this header. */
SERENETHREE_API serenethree_status SERENETHREE_CALL serenethree_get_abi_version(uint32_t* version) SERENETHREE_NOEXCEPT;

/* required receives the byte count including the NUL. Pass NULL and zero to query it. */
SERENETHREE_API serenethree_status SERENETHREE_CALL serenethree_get_version(char* buffer, size_t capacity, size_t* required) SERENETHREE_NOEXCEPT;

/* Handles are independent. Synchronize calls that share a handle.
   Board offsets are zero-based row-major. Width is 8 or 12. */
typedef struct serenethree_game serenethree_game;
typedef struct { uint8_t color, special, anchored; } serenethree_tile;
typedef struct { uint32_t width, score, best, moves, goals, challenges; } serenethree_summary;

enum { SERENETHREE_NO_MATCH = 0, SERENETHREE_MATCHED = 1, SERENETHREE_ANCHORED = 2 };

SERENETHREE_API serenethree_status SERENETHREE_CALL serenethree_create(uint32_t width, uint64_t seed, serenethree_game** out) SERENETHREE_NOEXCEPT;
SERENETHREE_API serenethree_status SERENETHREE_CALL serenethree_destroy(serenethree_game* game) SERENETHREE_NOEXCEPT;
/* Query the required tile count with NULL and zero. The summary is always returned on success. */
SERENETHREE_API serenethree_status SERENETHREE_CALL serenethree_get_board(const serenethree_game* game,
    serenethree_summary* summary, serenethree_tile* tiles, size_t capacity, size_t* required) SERENETHREE_NOEXCEPT;
SERENETHREE_API serenethree_status SERENETHREE_CALL serenethree_get_hint(serenethree_game* game,
    uint32_t* first, uint32_t* second) SERENETHREE_NOEXCEPT;
/* A valid adjacent swap that makes no match is successful with outcome SERENETHREE_NO_MATCH. */
SERENETHREE_API serenethree_status SERENETHREE_CALL serenethree_swap(serenethree_game* game,
    uint32_t first, uint32_t second, uint32_t goal_target, uint32_t* outcome) SERENETHREE_NOEXCEPT;

/* The UTF-8 message for the most recent failed call on this thread, or an empty string.
   Valid until the next call on this thread. */
SERENETHREE_API const char* SERENETHREE_CALL serenethree_last_error(void) SERENETHREE_NOEXCEPT;

#ifdef __cplusplus
}
#endif

#endif
