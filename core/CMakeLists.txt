file(STRINGS "${PROJECT_SOURCE_DIR}/Cargo.toml" cargo_version REGEX "^version = ")
if(NOT cargo_version STREQUAL "version = \"${PROJECT_VERSION}\"")
    message(FATAL_ERROR "Update the Cargo workspace version to match ${PROJECT_VERSION}.")
endif()

find_program(SERENE_CARGO cargo REQUIRED)
set(rust_target x86_64-pc-windows-msvc)
set(cargo_dir "${PROJECT_BINARY_DIR}/cargo")
set(rust_profile "$<IF:$<CONFIG:Debug>,debug,release>")
set(rust_flags --profile "$<IF:$<CONFIG:Debug>,dev,release>")
set(rust_library "${cargo_dir}/${rust_target}/${rust_profile}/serenethree_game.lib")
set(cargo_env "${CMAKE_COMMAND}" -E env
    "CARGO_TARGET_X86_64_PC_WINDOWS_MSVC_LINKER=${CMAKE_LINKER}"
    "CARGO_TARGET_DIR=${cargo_dir}")

add_custom_command(OUTPUT "${rust_library}"
    COMMAND ${cargo_env} "${SERENE_CARGO}" build --locked --target "${rust_target}" ${rust_flags}
    DEPENDS game/src/lib.rs game/src/game.rs game/src/board.rs game/src/powers.rs game/Cargo.toml
        "${PROJECT_SOURCE_DIR}/Cargo.toml" "${PROJECT_SOURCE_DIR}/Cargo.lock"
        "${PROJECT_SOURCE_DIR}/rust-toolchain.toml"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(serene_rust_build DEPENDS "${rust_library}")
add_library(serene_rust STATIC IMPORTED)
set_target_properties(serene_rust PROPERTIES
    IMPORTED_LOCATION_DEBUG "${cargo_dir}/${rust_target}/debug/serenethree_game.lib"
    IMPORTED_LOCATION "${cargo_dir}/${rust_target}/release/serenethree_game.lib"
    INTERFACE_LINK_LIBRARIES "kernel32;ntdll;userenv;ws2_32;advapi32;bcrypt")
add_dependencies(serene_rust serene_rust_build)

add_library(core STATIC src/version.cpp include/serenethree/core.h include/serenethree/core.hpp
    include/serenethree/version.hpp)
set_target_properties(core PROPERTIES OUTPUT_NAME serene-three-core POSITION_INDEPENDENT_CODE ON)
target_include_directories(core PUBLIC include PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(core PRIVATE serene_rust)
configure_file(src/version_config.hpp.in version_config.hpp @ONLY)
titania_set_warnings(core WARNINGS_AS_ERRORS)

if(BUILD_TESTING)
    add_test(NAME core.rust COMMAND ${cargo_env} "${SERENE_CARGO}" test --locked
        --target "${rust_target}" ${rust_flags} WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    add_test(NAME core.lint COMMAND ${CMAKE_COMMAND}
        -DCARGO=${SERENE_CARGO} -DLINKER=${CMAKE_LINKER} -DCARGO_DIR=${cargo_dir}
        -P "${PROJECT_SOURCE_DIR}/tests/lint.cmake" WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
endif()
