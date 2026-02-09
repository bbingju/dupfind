#ifndef DUPFIND_INTERACTIVE_H
#define DUPFIND_INTERACTIVE_H

#include "dupfind/dirgroup.h"
#include "dupfind/grouper.h"

#include <stdio.h>

int interactive_run(FILE *in, FILE *out,
                    const duplicate_result *result);
int interactive_run_by_dir(FILE *in, FILE *out,
                           const dir_group_result *result);

#endif
