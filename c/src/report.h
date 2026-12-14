#ifndef REPORT_H
#define REPORT_H

#include "util.h"

typedef struct {
    int line;
    char *phase;
    char *message;
} Problem;

void problem(List *list, int line, const char *phase, const char *message);
void show_problems(List *list, const char *word);

#endif
