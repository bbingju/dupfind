#include "dupfind/args.h"
#include "dupfind/dirgroup.h"
#include "dupfind/errors.h"
#include "dupfind/grouper.h"
#include "dupfind/interactive.h"
#include "dupfind/output.h"
#include "dupfind/progress.h"
#include "dupfind/walker.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#define DUPFIND_VERSION "0.1.0"

int main(int argc, char *argv[])
{
    dupfind_options opts;
    if (dupfind_parse_args(argc, argv, &opts) != 0) {
        dupfind_print_usage(argv[0]);
        return 1;
    }

    if (opts.show_help) {
        dupfind_print_usage(argv[0]);
        return 0;
    }

    if (opts.show_version) {
        printf("dupfind %s\n", DUPFIND_VERSION);
        return 0;
    }

    if (opts.interactive && opts.json_output) {
        dupfind_error("--interactive and --json cannot be used together");
        return 1;
    }

    for (int i = 0; i < opts.path_count; i++) {
        struct stat st;
        if (stat(opts.paths[i], &st) != 0) {
            dupfind_error_errno("'%s'", opts.paths[i]);
            return 1;
        }
        if (!S_ISDIR(st.st_mode)) {
            dupfind_error("'%s' is not a directory", opts.paths[i]);
            return 1;
        }
    }

    progress_ctx progress;
    progress_init(&progress);

    dynarray entries;
    if (walker_collect_files(opts.paths, opts.path_count,
                             opts.recursive, &progress, &entries) != 0) {
        dupfind_error("failed to collect files");
        return 1;
    }

    duplicate_result result;
    if (grouper_find_duplicates(&entries, &progress, &result) != 0) {
        walker_free_entries(&entries);
        dupfind_error("failed to find duplicates");
        return 1;
    }

    progress_done(&progress);

    if (opts.by_directory) {
        dir_group_result dir_result;
        if (dirgroup_build(&result, &dir_result) != 0) {
            grouper_free_result(&result);
            walker_free_entries(&entries);
            dupfind_error("failed to build directory groups");
            return 1;
        }
        if (opts.interactive)
            interactive_run_by_dir(stdin, stdout, &dir_result);
        else if (opts.json_output)
            output_print_json_by_dir(stdout, &dir_result);
        else
            output_print_text_by_dir(stdout, &dir_result);
        dirgroup_free(&dir_result);
    } else {
        if (opts.interactive)
            interactive_run(stdin, stdout, &result);
        else if (opts.json_output)
            output_print_json(stdout, &result);
        else
            output_print_text(stdout, &result);
    }

    grouper_free_result(&result);
    walker_free_entries(&entries);
    return 0;
}
