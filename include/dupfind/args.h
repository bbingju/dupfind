#ifndef DUPFIND_ARGS_H
#define DUPFIND_ARGS_H

#include <stdbool.h>

typedef struct {
    const char **paths;
    int          path_count;
    bool         json_output;
    bool         by_directory;
    bool         recursive;
    bool         interactive;
    bool         show_help;
    bool         show_version;
} dupfind_options;

int  dupfind_parse_args(int argc, char *argv[], dupfind_options *opts);
void dupfind_print_usage(const char *prog_name);

#endif
