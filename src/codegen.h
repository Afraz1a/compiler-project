#ifndef CODEGEN_H
#define CODEGEN_H

#include "util.h"
#include "parser.h"
#include "semantic.h"

/* One three address instruction: what to do, two things to do it to,
   and where the answer goes. A part that is not used holds "-". */
typedef struct {
    char *op;
    char *a;
    char *b;
    char *r;
} Quad;

List *generate(Node *tree, List *table);
void write_code(List *code, const char *path);
Quad *new_quad(const char *op, const char *a, const char *b,
               const char *r);

#endif
