#ifndef DUPFIND_OUTPUT_H
#define DUPFIND_OUTPUT_H

#include "dupfind/dirgroup.h"
#include "dupfind/grouper.h"

#include <stdio.h>

void output_print_text(FILE *fp, const duplicate_result *result);
void output_print_json(FILE *fp, const duplicate_result *result);

void output_print_text_by_dir(FILE *fp, const dir_group_result *result);
void output_print_json_by_dir(FILE *fp, const dir_group_result *result);

#endif
