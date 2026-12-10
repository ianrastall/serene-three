#pragma once

#include <serenethree/core.h>

#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace serenethree {

enum class Outcome : uint32_t { noMatch, matched, anchored };
enum class Stage : uint32_t { stable, rejectedSwap, acceptedSwap, clear, refill, shuffle };

class Game {
public:
    explicit Game(uint32_t width, uint64_t seed)
    {
        st_game* game{};
        check(st_game_create(width, seed, &game));
        game_.reset(game);
    }

    void reset(uint32_t width, uint64_t seed) { check(st_game_reset(game_.get(), width, seed)); }

    [[nodiscard]] st_frame snapshot() const
    {
        st_frame result{};
        check(st_game_snapshot(game_.get(), &result));
        return result;
    }

    [[nodiscard]] std::pair<Outcome, std::vector<st_frame>> play(uint32_t a, uint32_t b, uint32_t target)
    {
        uint32_t outcome{}, count{};
        check(st_game_turn(game_.get(), a, b, target, &outcome, &count));
        std::vector<st_frame> frames(count);
        for (uint32_t index = 0; index < count; ++index) {
            check(st_game_frame(game_.get(), index, &frames[index]));
        }
        return {static_cast<Outcome>(outcome), std::move(frames)};
    }

    [[nodiscard]] std::pair<uint32_t, uint32_t> hint()
    {
        std::pair<uint32_t, uint32_t> move{};
        check(st_game_hint(game_.get(), &move.first, &move.second));
        return move;
    }

    void drain() { check(st_game_drain(game_.get())); }

    [[nodiscard]] std::vector<uint8_t> save() const
    {
        size_t size{};
        check(st_game_save(game_.get(), nullptr, 0, &size));
        std::vector<uint8_t> bytes(size);
        check(st_game_save(game_.get(), bytes.data(), bytes.size(), &size));
        return bytes;
    }

    bool restore(std::span<const uint8_t> bytes)
    {
        return st_game_load(game_.get(), bytes.data(), bytes.size()) == 0;
    }

private:
    struct Destroy {
        void operator()(st_game* game) const noexcept { st_game_destroy(game); }
    };

    static void check(int32_t status)
    {
        if (status == 1) { throw std::invalid_argument("Invalid game argument"); }
        if (status != 0) { throw std::runtime_error("Game engine operation failed"); }
    }

    std::unique_ptr<st_game, Destroy> game_;
};

}
