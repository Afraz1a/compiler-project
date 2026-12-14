#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include "util.h"

typedef struct {
    int spot;        /* where the instruction sits in memory */
    Bytes *chunk;    /* the bytes it became */
    char *body;      /* the line it came from */
} Piece;

typedef struct {
    Bytes *image;    /* the whole program */
    List *listing;   /* one Piece per line that made bytes */
    char *trouble;   /* NULL when all went well */
} Program;

Program *assemble(List *lines);
void write_program(Program *p, const char *path);
void write_listing(Program *p, const char *path);

#endif
