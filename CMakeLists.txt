cmake_minimum_required(VERSION 3.16)
project(dupfind VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror -Wshadow -Wstrict-prototypes)
add_compile_definitions(_XOPEN_SOURCE=700 _DEFAULT_SOURCE)

find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
