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
    return 0;
}
