#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "util.h"
#include "codegen.h"

#define COUNTERS 8

typedef struct {
    List *code;
    int before;
    int after;
    int counts[COUNTERS];
} Result;

Result *optimize(List *code);
void write_report(Result *r, const char *path);

#endif
