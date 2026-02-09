#include "dupfind/args.h"

#include <getopt.h>
#include <stdio.h>
#include <string.h>

static const char *default_path = ".";

static const struct option long_options[] = {
    {"json",         no_argument, NULL, 'j'},
    {"by-directory", no_argument, NULL, 'd'},
    {"interactive",  no_argument, NULL, 'i'},
    {"no-recursive", no_argument, NULL, 'n'},
    {"help",         no_argument, NULL, 'h'},
    {"version",      no_argument, NULL, 'v'},
    {NULL,           0,           NULL,  0 },
};

int dupfind_parse_args(int argc, char *argv[], dupfind_options *opts)
{
    memset(opts, 0, sizeof(*opts));
    opts->recursive = true;

    optind = 1;
    int ch;
    while ((ch = getopt_long(argc, argv, "jdinhv", long_options, NULL)) != -1) {
        switch (ch) {
        case 'j':
            opts->json_output = true;
            break;
        case 'd':
            opts->by_directory = true;
            break;
        case 'i':
            opts->interactive = true;
            break;
        case 'n':
            opts->recursive = false;
            break;
        case 'h':
            opts->show_help = true;
            return 0;
        case 'v':
            opts->show_version = true;
            return 0;
        default:
            return -1;
        }
    }

    if (optind < argc) {
        opts->paths = (const char **)&argv[optind];
        opts->path_count = argc - optind;
    } else {
        opts->paths = &default_path;
        opts->path_count = 1;
    }

    return 0;
}

void dupfind_print_usage(const char *prog_name)
{
    printf("Usage: %s [OPTIONS] [PATH...]\n"
           "\n"
           "Find duplicate files.\n"
           "\n"
           "Options:\n"
           "  -j, --json           Output results as JSON\n"
           "  -d, --by-directory   Group duplicates by directory pair\n"
           "  -i, --interactive    Interactively select files to delete\n"
           "  -n, --no-recursive   Do not recurse into subdirectories\n"
           "  -h, --help           Show this help message\n"
           "  -v, --version        Show version\n"
           "\n"
           "If no PATH is given, the current directory is used.\n",
           prog_name);
}
