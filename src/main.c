#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"
#include "report.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "codegen.h"
#include "optimizer.h"

static char *read_file(const char *path)
{
    FILE *in = fopen(path, "rb");
    long size;
    char *text;

    if (in == NULL) {
        fprintf(stderr, "cannot open %s\n", path);
        exit(1);
    }
    fseek(in, 0, SEEK_END);
    size = ftell(in);
    fseek(in, 0, SEEK_SET);
    text = mem((size_t)size + 1);
    if (fread(text, 1, (size_t)size, in) != (size_t)size) {
        fclose(in);
        fprintf(stderr, "cannot read %s\n", path);
        exit(1);
    }
    text[size] = '\0';
    fclose(in);
    return text;
}

static char *base_name(const char *path)
{
    const char *start = path;
    const char *p;
    char *out;
    int n;

    for (p = path; *p != '\0'; p++)
        if (*p == '/' || *p == '\\')
            start = p + 1;
    n = (int)strlen(start);
    for (p = start + n; p > start; p--)
        if (*p == '.') {
            n = (int)(p - start);
            break;
        }
    out = copy_part(start, n);
    return out;
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "examples/search.citu";
    char *source = read_file(path);
    char *name = base_name(path);
    List *errors = new_list();
    List *tokens;
    Node *tree;
    Checker *checker;
    List *quads = new_list();
    Result *better = NULL;

    tokens = scan(source, errors);
    write_tokens(tokens, join(join("build/", name), ".tokens"));

    tree = parse(tokens, errors);
    checker = check(tree, errors);
    write_tree(tree, join(join("build/", name), ".tree"));
    write_symbols(checker, join(join("build/", name), ".symbols"));

    printf("input file : %s\n", path);
    printf("tokens : %d\n", tokens->count);
    if (errors->count == 0) {
        quads = generate(tree, checker->table);
        write_code(quads, join(join("build/", name), ".tac"));

        better = optimize(quads);
        write_code(better->code, join(join("build/", name), ".opt.tac"));
        write_report(better, join(join("build/", name), ".report"));
    }

    printf("symbols : %d\n", checker->table->count);
    printf("instructions : %d\n", quads->count);
    printf("after optimizer : %d\n", better == NULL ? 0 : better->after);

    if (errors->count > 0)
        show_problems(errors, "error");
    else
        printf("errors : 0\n");

    if (checker->warnings->count > 0)
        show_problems(checker->warnings, "warning");
    else
        printf("warnings : 0\n");

    free_all();
    return errors->count > 0 ? 1 : 0;
}
