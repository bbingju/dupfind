add_library(libdupfind STATIC
    dynarray.c
    errors.c
    args.c
    hasher.c
    walker.c
    grouper.c
    dirgroup.c
    output.c
    interactive.c
    progress.c
)

target_include_directories(libdupfind PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(libdupfind PUBLIC OpenSSL::Crypto)

add_executable(dupfind main.c)
target_link_libraries(dupfind PRIVATE libdupfind)
