#ifndef PARSER_H
#define PARSER_H

#include "util.h"
#include "lexer.h"

typedef struct Node Node;

/* One node holds the fields of every kind of node. Only the ones that
   belong to its kind are filled in, which keeps the tree to one plain
   struct instead of a union that has to be unpacked everywhere. */
struct Node {
    char *kind;        /* Program, Declare, Binary, Number and so on */
    int line;
    char *type;        /* filled in by the semantic part */
    void *symbol;      /* the Symbol it refers to, filled in later */

    char *name;        /* Declare Array Set SetItem Name Item */
    char *datatype;    /* Declare Array */
    char *op;          /* Binary */
    char *text;        /* Text RealNumber */
    long long number;  /* Number Character, and the size of an Array */

    Node *value;       /* Declare Set SetItem Negate Not */
    Node *index;       /* SetItem Item */
    Node *left;        /* Binary */
    Node *right;       /* Binary */
    Node *test;        /* If While */
    Node *yes;         /* the block of If, the body of While */
    Node *no;          /* the wagarna block of If */
    List *body;        /* Program and Block: statements. Print: items */
};

Node *parse(List *tokens, List *errors);
void write_tree(Node *tree, const char *path);
const char *type_name_of(const char *kind);

#endif
