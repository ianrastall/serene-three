#include <serenethree/core.hpp>
#include <serenethree/version.hpp>

#include <chrono>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[])
{
    const auto command = argc == 2 ? std::string_view(argv[1]) : std::string_view{};
    if (command == "--version") {
        std::cout << "serene-three-cli " << serenethree::version() << '\n';
        return 0;
    }
    if (command == "--benchmark") {
        using namespace std::chrono;
        for (const uint32_t width : {8, 12}) {
            constexpr int seeds = 20;
            constexpr int moves = 100;
            uint64_t checksum = 0;
            const auto start = steady_clock::now();
            for (int seed = 1; seed <= seeds; ++seed) {
                serenethree::Game game(width, static_cast<uint64_t>(seed));
                for (int n = 0; n < moves; ++n) {
                    const auto [a, b] = game.hint();
                    const auto [result, frames] = game.play(a, b, 20);
                    if (result != serenethree::Outcome::matched) { return 1; }
                    checksum += frames.size();
                }
                checksum += game.snapshot().state.score;
            }
            const auto elapsed = duration<double, std::milli>(steady_clock::now() - start).count();
            std::cout << width << "x" << width << " | " << seeds * moves << " moves | "
                      << elapsed << " ms | " << elapsed / (seeds * moves)
                      << " ms/move | checksum " << checksum << '\n';
        }
        return 0;
    }
    std::cout << "Usage: serene-three-cli --version | --benchmark\n";
    return command.empty() ? 0 : 2;
}
