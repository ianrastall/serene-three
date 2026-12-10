execute_process(COMMAND "${CARGO}" fmt --check COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" -E env
    "CARGO_TARGET_X86_64_PC_WINDOWS_MSVC_LINKER=${LINKER}" "CARGO_TARGET_DIR=${CARGO_DIR}"
    "${CARGO}" clippy --locked --all-targets --target x86_64-pc-windows-msvc -- -D warnings
    COMMAND_ERROR_IS_FATAL ANY)
