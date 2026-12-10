#include <serenethree_c.h>

#include <serenethree/version.hpp>

#include <cstring>

namespace {

constexpr uint32_t abiVersion = 1;
thread_local const char* lastError = "";

serenethree_status fail(serenethree_status status, const char* message) noexcept
{
    lastError = message;
    return status;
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

const char* SERENETHREE_CALL serenethree_last_error(void) noexcept
{
    return lastError;
}
