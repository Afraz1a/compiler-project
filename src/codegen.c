#include <stdio.h>
#include <string.h>

#include "codegen.h"

typedef struct {
    List *code;
    int temps;
    int labels;
    List *exits;    /* where nikal jumps to, one per jabtak we are in */
} Maker;

static char *expression(Maker *m, Node *n);
static void statement(Maker *m, Node *n);

static const char *name_of_op(const char *op)
{
    if (same(op, "+")) return "add";
    if (same(op, "-")) return "sub";
    if (same(op, "*")) return "mul";
    if (same(op, "/")) return "div";
    if (same(op, "%")) return "mod";
    if (same(op, "=")) return "eq";
    if (same(op, "!=")) return "ne";
    if (same(op, "<")) return "lt";
    if (same(op, "<=")) return "le";
    if (same(op, ">")) return "gt";
    if (same(op, ">=")) return "ge";
    return op;
}

Quad *new_quad(const char *op, const char *a, const char *b,
               const char *r)
{
    Quad *q = mem(sizeof(Quad));
    q->op = copy_text(op);
    q->a = copy_text(a);
    q->b = copy_text(b);
    q->r = copy_text(r);
    return q;
}

static void emit(Maker *m, const char *op, const char *a, const char *b,
                 const char *r)
{
    add(m->code, new_quad(op, a, b, r));
}

static char *new_temp(Maker *m)
{
    char *name = join("t", from_number(m->temps));
    m->temps++;
    return name;
}

static char *new_label(Maker *m)
{
    char *name = join("L", from_number(m->labels));
    m->labels++;
    return name;
}

static char *slot_of(Node *n)
{
    Symbol *s = n->symbol;
    return s != NULL ? s->slot : n->name;
}

static char *short_circuit(Maker *m, Node *n)
{
    char *target = new_temp(m);
    char *done = new_label(m);

    if (same(n->op, "aur")) {
        emit(m, "copy", "0", "-", target);
        emit(m, "iffalse", expression(m, n->left), done, "-");
        emit(m, "iffalse", expression(m, n->right), done, "-");
        emit(m, "copy", "1", "-", target);
    } else {
        emit(m, "copy", "1", "-", target);
        emit(m, "iftrue", expression(m, n->left), done, "-");
        emit(m, "iftrue", expression(m, n->right), done, "-");
        emit(m, "copy", "0", "-", target);
    }
    emit(m, "label", done, "-", "-");
    return target;
}

static char *expression(Maker *m, Node *n)
{
    if (same(n->kind, "Number"))
        return from_number(n->number);
    if (same(n->kind, "RealNumber"))
        return n->text;
    if (same(n->kind, "Character")) {
        Text *t = new_text();
        add_char(t, '\'');
        add_char(t, (char)n->number);
        add_char(t, '\'');
        return t->text;
    }
    if (same(n->kind, "Name"))
        return slot_of(n);
    if (same(n->kind, "Item")) {
        char *where = expression(m, n->index);
        char *target = new_temp(m);
        emit(m, "load", slot_of(n), where, target);
        return target;
    }
    if (same(n->kind, "Negate")) {
        char *target = new_temp(m);
        emit(m, "neg", expression(m, n->value), "-", target);
        return target;
    }
    if (same(n->kind, "Not")) {
        char *target = new_temp(m);
        emit(m, "not", expression(m, n->value), "-", target);
        return target;
    }
    if (same(n->op, "aur") || same(n->op, "ya"))
        return short_circuit(m, n);
    {
        char *left = expression(m, n->left);
        char *right = expression(m, n->right);
        char *target = new_temp(m);
        emit(m, name_of_op(n->op), left, right, target);
        return target;
    }
}

static void do_if(Maker *m, Node *n)
{
    char *test = expression(m, n->test);
    if (n->no == NULL) {
        char *done = new_label(m);
        emit(m, "iffalse", test, done, "-");
        statement(m, n->yes);
        emit(m, "label", done, "-", "-");
    } else {
        char *other = new_label(m);
        char *done = new_label(m);
        emit(m, "iffalse", test, other, "-");
        statement(m, n->yes);
        emit(m, "goto", done, "-", "-");
        emit(m, "label", other, "-", "-");
        statement(m, n->no);
        emit(m, "label", done, "-", "-");
    }
}

static void do_while(Maker *m, Node *n)
{
    char *top = new_label(m);
    char *done = new_label(m);

    emit(m, "label", top, "-", "-");
    emit(m, "iffalse", expression(m, n->test), done, "-");
    add(m->exits, done);
    statement(m, n->yes);
    m->exits->count--;
    emit(m, "goto", top, "-", "-");
    emit(m, "label", done, "-", "-");
}

static void do_print(Maker *m, Node *n)
{
    int i;
    for (i = 0; i < n->body->count; i++) {
        Node *item = at(n->body, i);
        if (same(item->kind, "Text")) {
            Text *t = new_text();
            add_char(t, '"');
            add_text(t, item->text);
            add_char(t, '"');
            emit(m, "write", t->text, "-", "-");
        } else {
            emit(m, "write", expression(m, item), "-", "-");
        }
    }
    emit(m, "line", "-", "-", "-");
}

static void statement(Maker *m, Node *n)
{
    int i;

    if (same(n->kind, "Declare")) {
        if (n->value != NULL)
            emit(m, "copy", expression(m, n->value), "-", slot_of(n));
    } else if (same(n->kind, "Set")) {
        emit(m, "copy", expression(m, n->value), "-", slot_of(n));
    } else if (same(n->kind, "SetItem")) {
        char *where = expression(m, n->index);
        char *what = expression(m, n->value);
        emit(m, "store", where, what, slot_of(n));
    } else if (same(n->kind, "Block") || same(n->kind, "Program")) {
        for (i = 0; i < n->body->count; i++)
            statement(m, at(n->body, i));
    } else if (same(n->kind, "If")) {
        do_if(m, n);
    } else if (same(n->kind, "While")) {
        do_while(m, n);
    } else if (same(n->kind, "Break")) {
        if (m->exits->count > 0)
            emit(m, "goto", at(m->exits, m->exits->count - 1), "-", "-");
    } else if (same(n->kind, "Print")) {
        do_print(m, n);
    }
}

List *generate(Node *tree, List *table)
{
    Maker m;
    int i;

    m.code = new_list();
    m.temps = 0;
    m.labels = 0;
    m.exits = new_list();

    /* Reserve room for every variable first, so the list of
       instructions says on its own what storage the program needs. */
    for (i = 0; i < table->count; i++) {
        Symbol *s = at(table, i);
        emit(&m, "alloc", s->datatype, from_number(s->length), s->slot);
    }

    for (i = 0; i < tree->body->count; i++)
        statement(&m, at(tree->body, i));

    emit(&m, "stop", "-", "-", "-");
    return m.code;
}

void write_code(List *code, const char *path)
{
    FILE *out = fopen(path, "w");
    int i;

    if (out == NULL)
        return;
    fprintf(out, "INDEX , OP , ARG1 , ARG2 , RESULT\n");
    fprintf(out, "-----------------------------------\n");
    for (i = 0; i < code->count; i++) {
        Quad *q = at(code, i);
        fprintf(out, "%d , %s , %s , %s , %s\n", i, q->op, q->a, q->b,
                q->r);
    }
    fprintf(out, "-----------------------------------\n");
    fprintf(out, "total instructions = %d\n", code->count);
    fclose(out);
}
