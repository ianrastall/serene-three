#include <serenethree/version.hpp>

#include "version_config.hpp"

std::string_view serenethree::version() noexcept
{
    return SERENETHREE_PROJECT_VERSION;
}
