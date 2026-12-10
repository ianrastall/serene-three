#include <serenethree_c.h>

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "Line %d: %s (%s)\n", __LINE__, #condition, serenethree_last_error()); \
        return 1; \
    } \
} while (0)

int main(void)
{
    uint32_t abi_version = 0;
    size_t required = 0;
    char version[64] = "";

    CHECK(serenethree_get_abi_version(NULL) == SERENETHREE_INVALID_ARGUMENT);
    CHECK(serenethree_last_error()[0] != '\0');
    CHECK(serenethree_get_abi_version(&abi_version) == SERENETHREE_OK);
    CHECK(abi_version >= 1 && serenethree_last_error()[0] == '\0');

    CHECK(serenethree_get_version(NULL, 0, &required) == SERENETHREE_OK);
    CHECK(required > 1 && required <= sizeof(version));
    CHECK(serenethree_get_version(version, required - 1, &required) == SERENETHREE_BUFFER_TOO_SMALL);
    CHECK(version[0] == '\0' && serenethree_last_error()[0] != '\0');
    CHECK(serenethree_get_version(version, required, &required) == SERENETHREE_OK);
    CHECK(strlen(version) + 1 == required && serenethree_last_error()[0] == '\0');
    serenethree_game* game = NULL;
    serenethree_summary summary = {0};
    serenethree_tile tiles[64] = {{0}};
    uint32_t first = 0, second = 0, outcome = 0;
    CHECK(serenethree_create(10, 7, &game) == SERENETHREE_INVALID_ARGUMENT);
    CHECK(game == NULL);
    CHECK(serenethree_create(8, 7, &game) == SERENETHREE_OK);
    CHECK(serenethree_get_board(game, &summary, NULL, 0, &required) == SERENETHREE_OK);
    CHECK(summary.width == 8 && summary.score == 0 && required == 64);
    CHECK(serenethree_get_board(game, &summary, tiles, 63, &required) == SERENETHREE_BUFFER_TOO_SMALL);
    CHECK(serenethree_get_board(game, &summary, tiles, 64, &required) == SERENETHREE_OK);
    CHECK(tiles[63].color >= 1 && tiles[63].color <= 6);
    CHECK(serenethree_get_hint(game, &first, &second) == SERENETHREE_OK);
    CHECK(serenethree_swap(game, first, second, 0, &outcome) == SERENETHREE_INVALID_ARGUMENT);
    CHECK(serenethree_swap(game, first, second, 20, &outcome) == SERENETHREE_OK);
    CHECK(outcome == SERENETHREE_MATCHED);
    CHECK(serenethree_get_board(game, &summary, NULL, 0, &required) == SERENETHREE_OK);
    CHECK(summary.moves == 1 && summary.score >= 30);
    CHECK(serenethree_destroy(game) == SERENETHREE_OK);
    return 0;
}
