#include <serenethree_c.h>

#include <serenethree/core.hpp>
#include <serenethree/version.hpp>

#include <cstring>

struct serenethree_game {
    explicit serenethree_game(uint32_t width, uint64_t seed) : value(width, seed) {}
    serenethree::Game value;
};

namespace {

constexpr uint32_t abiVersion = 1;
thread_local const char* lastError = "";

serenethree_status fail(serenethree_status status, const char* message) noexcept
{
    lastError = message;
    return status;
}

template<class Operation>
serenethree_status guarded(Operation operation) noexcept
{
    lastError = "";
    try {
        return operation();
    } catch (const std::invalid_argument&) {
        return fail(SERENETHREE_INVALID_ARGUMENT, "Use adjacent board offsets and a goal target from 5 to 60.");
    } catch (...) {
        return fail(SERENETHREE_INTERNAL_ERROR, "The game engine could not complete the operation.");
    }
}

}

serenethree_status SERENETHREE_CALL serenethree_get_abi_version(uint32_t* version) noexcept
{
    lastError = "";
    if (!version) {
        return fail(SERENETHREE_INVALID_ARGUMENT, "An ABI version output is required.");
    }
    *version = abiVersion;
    return SERENETHREE_OK;
}

serenethree_status SERENETHREE_CALL serenethree_get_version(char* buffer, size_t capacity, size_t* required) noexcept
{
    lastError = "";
    if (!required || (!buffer && capacity != 0)) {
        return fail(SERENETHREE_INVALID_ARGUMENT, "Provide a size output and a valid buffer or zero capacity.");
    }

    const auto version = serenethree::version();
    *required = version.size() + 1;
    if (!buffer) {
        return SERENETHREE_OK;
    }
    if (capacity < *required) {
        return fail(SERENETHREE_BUFFER_TOO_SMALL, "The version buffer is too small.");
    }

    std::memcpy(buffer, version.data(), version.size());
    buffer[version.size()] = '\0';
    return SERENETHREE_OK;
}

serenethree_status SERENETHREE_CALL serenethree_create(uint32_t width, uint64_t seed, serenethree_game** out) noexcept
{
    return guarded([&]() -> serenethree_status {
        if (!out) { return fail(SERENETHREE_INVALID_ARGUMENT, "Provide a game handle output."); }
        *out = nullptr;
        if (width != 8 && width != 12) { return fail(SERENETHREE_INVALID_ARGUMENT, "Use board width 8 or 12."); }
        *out = new serenethree_game(width, seed);
        return SERENETHREE_OK;
    });
}

serenethree_status SERENETHREE_CALL serenethree_destroy(serenethree_game* game) noexcept
{
    lastError = "";
    delete game;
    return SERENETHREE_OK;
}

serenethree_status SERENETHREE_CALL serenethree_get_board(const serenethree_game* game,
    serenethree_summary* summary, serenethree_tile* tiles, size_t capacity, size_t* required) noexcept
{
    return guarded([&]() -> serenethree_status {
        if (!game || !summary || !required || (!tiles && capacity != 0)) {
            return fail(SERENETHREE_INVALID_ARGUMENT, "Provide a game, summary, tile count, and valid tile buffer.");
        }
        const auto frame = game->value.snapshot();
        const auto& state = frame.state;
        *required = state.width * state.width;
        if (tiles && capacity < *required) {
            return fail(SERENETHREE_BUFFER_TOO_SMALL, "The board buffer is too small.");
        }
        *summary = {state.width, state.score, state.best, state.moves, state.goals, state.challenges};
        if (tiles) {
            for (size_t i = 0; i < *required; ++i) {
                const auto tile = frame.tiles[i];
                tiles[i] = {tile.color, tile.kind, tile.locked};
            }
        }
        return SERENETHREE_OK;
    });
}

serenethree_status SERENETHREE_CALL serenethree_get_hint(serenethree_game* game, uint32_t* first, uint32_t* second) noexcept
{
    return guarded([&]() -> serenethree_status {
        if (!game || !first || !second || first == second) {
            return fail(SERENETHREE_INVALID_ARGUMENT, "Provide a game and two separate tile offset outputs.");
        }
        const auto [a, b] = game->value.hint();
        *first = a;
        *second = b;
        return SERENETHREE_OK;
    });
}

serenethree_status SERENETHREE_CALL serenethree_swap(serenethree_game* game,
    uint32_t first, uint32_t second, uint32_t goal_target, uint32_t* outcome) noexcept
{
    return guarded([&]() -> serenethree_status {
        if (!game || !outcome) { return fail(SERENETHREE_INVALID_ARGUMENT, "Provide a game and an outcome output."); }
        *outcome = static_cast<uint32_t>(game->value.play(first, second, goal_target).first);
        return SERENETHREE_OK;
    });
}

const char* SERENETHREE_CALL serenethree_last_error(void) noexcept
{
    return lastError;
}
