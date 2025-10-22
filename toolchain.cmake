set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR riscv64)
#set(CMAKE_C_COMPILER /home/emilyvs/Projects/testoc2r/riscv64-linux-musl-cross/bin/riscv64-linux-musl-gcc)
#set(CMAKE_CXX_COMPILER /home/emilyvs/Projects/testoc2r/riscv64-linux-musl-cross/bin/riscv64-linux-musl-g++)

set(triple riscv64-linux-musl)
set(sysroot ${CMAKE_CURRENT_LIST_DIR}/riscv64-linux-musl-cross/riscv64-linux-musl)
set(sysroot ${CMAKE_CURRENT_LIST_DIR}/riscv64-linux-musl-cross)

set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET ${triple})
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_CXX_COMPILER_TARGET ${triple})

add_compile_options(--sysroot=${sysroot} --gcc-toolchain=${gcc_toolchain} -flto)
add_link_options(--sysroot=${sysroot} --gcc-toolchain=${gcc_toolchain} -fuse-ld=lld -flto)

set(CMAKE_FIND_ROOT_PATH )
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
