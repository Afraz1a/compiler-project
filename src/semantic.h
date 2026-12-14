#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "util.h"
#include "parser.h"

typedef struct {
    char *name;      /* as written in the program */
    char *slot;      /* the name used in the generated code */
    char *kind;      /* scalar or array */
    char *datatype;  /* char int16 uint16 int32 uint32 real */
    int length;      /* how many elements, 1 for a plain variable */
    int offset;      /* where it sits, in bytes */
    int scope;       /* which scope it was declared in */
    int line;
    int assigned;    /* has it been given a value yet */
} Symbol;

typedef struct {
    List *errors;
    List *warnings;
    List *scopes;    /* a list of lists of Symbol, innermost last */
    List *table;     /* every symbol ever declared, in order */
    List *used;      /* every slot name taken, to keep them unique */
    int offset;
    int depth;       /* how many jabtak loops we are inside */
} Checker;

Checker *check(Node *tree, List *errors);
void write_symbols(Checker *c, const char *path);
int width_of(const char *datatype);

#endif
