#include "dupfind/walker.h"
#include "dupfind/errors.h"

#include <dirent.h>
#include <errno.h>
#include <ftw.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static dynarray      *s_entries;
static bool           s_recursive;
static progress_ctx  *s_progress;

static int nftw_callback(const char *fpath, const struct stat *sb,
                         int typeflag, struct FTW *ftwbuf)
{
    (void)ftwbuf;

    if (!s_recursive && ftwbuf->level > 1)
        return 0;

    if (typeflag == FTW_DNR) {
        dupfind_warn_errno("cannot read directory '%s'", fpath);
        return 0;
    }

    if (typeflag != FTW_F)
        return 0;

    if (!S_ISREG(sb->st_mode))
        return 0;

    char *path_copy = strdup(fpath);
    if (!path_copy)
        return -1;

    file_entry entry = {
        .path = path_copy,
        .size = sb->st_size,
    };

    if (dynarray_push(s_entries, &entry) != 0) {
        free(path_copy);
        return -1;
    }

    if (s_progress && (s_entries->count % 1000) == 0)
        progress_scan(s_progress, s_entries->count);

    return 0;
}

int walker_collect_files(const char **paths, int path_count, bool recursive,
                         progress_ctx *progress, dynarray *out_entries)
{
    dynarray_init(out_entries, sizeof(file_entry));
    s_entries = out_entries;
    s_recursive = recursive;
    s_progress = progress;

    for (int i = 0; i < path_count; i++) {
        int ret = nftw(paths[i], nftw_callback, 20, FTW_PHYS);
        if (ret == -1) {
            dupfind_warn_errno("cannot traverse '%s'", paths[i]);
        } else if (ret < 0) {
            walker_free_entries(out_entries);
            s_entries = NULL;
            s_progress = NULL;
            return -1;
        }
    }

    if (progress)
        progress_scan(progress, out_entries->count);

    s_entries = NULL;
    s_progress = NULL;
    return 0;
}

void walker_free_entries(dynarray *entries)
{
    for (size_t i = 0; i < entries->count; i++) {
        file_entry *e = dynarray_get(entries, i);
        free(e->path);
    }
    dynarray_free(entries);
}
