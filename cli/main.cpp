#include <serenethree/version.hpp>

#include <cstdio>
#include <print>
#include <string_view>

int main(int argc, char* argv[])
{
    const std::string_view command = argc > 1 ? argv[1] : "";
    if (command == "--version") {
        std::println("serene-three-cli {}", serenethree::version());
        return 0;
    }
    std::println(stderr, "Usage: serene-three-cli --version");
    return command.empty() || command == "--help" ? 0 : 2;
}
