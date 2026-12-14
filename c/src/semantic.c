#include <stdio.h>
#include <string.h>

#include "semantic.h"
#include "report.h"

/* The six types a program can declare, with how wide they are, which
   one wins when two meet, and how far they stretch. */
static const char *type_names[] = {
    "char", "int16", "uint16", "int32", "uint32", "real", NULL
};
static const int type_widths[] = {1, 2, 2, 4, 4, 8};
static const int type_ranks[] = {1, 2, 3, 4, 5, 6};
static const long long type_low[] = {
    -128LL, -32768LL, 0LL, -2147483648LL, 0LL, 0LL
};
static const long long type_high[] = {
    127LL, 32767LL, 65535LL, 2147483647LL, 4294967295LL, 0LL
};

static int index_of(const char *datatype)
{
    int i;
    for (i = 0; type_names[i] != NULL; i++)
        if (same(datatype, type_names[i]))
            return i;
    return -1;
}

int width_of(const char *datatype)
{
    int i = index_of(datatype);
    return i < 0 ? 0 : type_widths[i];
}

static int is_number_type(const char *t)
{
    return t != NULL && index_of(t) >= 0;
}

static int is_whole_type(const char *t)
{
    return is_number_type(t) && !same(t, "real");
}

/* When two numbers meet, which type does the answer have. A plain
   number written in the program takes the type of whatever it meets. */
static const char *common(const char *a, const char *b)
{
    int ia, ib;
    const char *wider;

    if (same(a, "number"))
        return same(b, "number") ? "int32" : b;
    if (same(b, "number"))
        return a;
    if (same(a, "real") || same(b, "real"))
        return "real";
    ia = index_of(a);
    ib = index_of(b);
    wider = type_ranks[ia] >= type_ranks[ib] ? a : b;
    if (same(wider, "char"))
        return "int16";
    return wider;
}

static void say_error(Checker *c, Node *n, const char *message)
{
    problem(c->errors, n->line, "semantic", message);
}

static void say_warning(Checker *c, Node *n, const char *message)
{
    problem(c->warnings, n->line, "semantic", message);
}

static List *innermost(Checker *c)
{
    return at(c->scopes, c->scopes->count - 1);
}

static Symbol *declare(Checker *c, Node *n, const char *name,
                       const char *kind, const char *datatype, int length)
{
    List *scope = innermost(c);
    Symbol *s;
    char *slot;
    int i;

    for (i = 0; i < scope->count; i++) {
        Symbol *other = at(scope, i);
        if (same(other->name, name)) {
            say_error(c, n, join(name, " is already declared"));
            return NULL;
        }
    }

    slot = copy_text(name);
    for (i = 0; i < c->used->count; i++)
        if (same(slot, (char *)at(c->used, i))) {
            slot = join(join(name, "_"), from_number(c->scopes->count));
            break;
        }
    add(c->used, slot);

    s = mem(sizeof(Symbol));
    s->name = copy_text(name);
    s->slot = slot;
    s->kind = copy_text(kind);
    s->datatype = copy_text(datatype);
    s->length = length;
    s->offset = c->offset;
    s->scope = c->scopes->count - 1;
    s->line = n->line;
    s->assigned = 0;
    c->offset += width_of(datatype) * length;

    add(scope, s);
    add(c->table, s);
    return s;
}

static Symbol *find(Checker *c, const char *name)
{
    int i, j;
    for (i = c->scopes->count - 1; i >= 0; i--) {
        List *scope = at(c->scopes, i);
        for (j = 0; j < scope->count; j++) {
            Symbol *s = at(scope, j);
            if (same(s->name, name))
                return s;
        }
    }
    return NULL;
}

static const char *expression(Checker *c, Node *n);
static void statement(Checker *c, Node *n);

static void do_block(Checker *c, Node *n)
{
    int i;
    add(c->scopes, new_list());
    for (i = 0; i < n->body->count; i++)
        statement(c, at(n->body, i));
    c->scopes->count--;
}

/* Can a value of type found be put into a place of type target. */
static void store(Checker *c, Node *n, const char *target,
                  const char *found, const char *name)
{
    if (found == NULL)
        return;
    if (same(found, "truth") || same(found, "text")) {
        say_error(c, n, join(join(join("cannot store a ", found),
                                  " value in "), name));
        return;
    }
    if (same(found, "number"))
        return;
    if (same(target, found) || same(target, "real"))
        return;
    if (same(found, "real")) {
        say_error(c, n, join(join(join("cannot store a real value in ",
                                       name), " of type "), target));
        return;
    }
    if (width_of(found) > width_of(target))
        say_error(c, n, join(join(join(join("a ", found),
                                       " value does not fit in "),
                                  join(name, " of type ")), target));
}

/* A number written straight into the program must fit its type. */
static void fits(Checker *c, Node *n, const char *target)
{
    long long value;
    int i = index_of(target);

    if (i < 0 || same(target, "real"))
        return;
    if (same(n->kind, "Number"))
        value = n->number;
    else if (same(n->kind, "Negate") && same(n->value->kind, "Number"))
        value = -n->value->number;
    else
        return;

    if (value < type_low[i] || value > type_high[i])
        say_error(c, n, join(join(from_number(value),
                                  " does not fit in "), target));
}

static void check_index(Checker *c, Symbol *s, Node *where)
{
    const char *found = expression(c, where);
    long long value;

    if (found == NULL)
        return;
    if (!same(found, "number") && !is_whole_type(found)) {
        say_error(c, where, "an index must be a whole number");
        return;
    }
    if (same(where->kind, "Number"))
        value = where->number;
    else if (same(where->kind, "Negate")
             && same(where->value->kind, "Number"))
        value = -where->value->number;
    else
        return;

    if (value < 0 || value >= s->length)
        say_error(c, where, join(join(join("index ", from_number(value)),
                                      " is outside "), s->name));
}

static void condition(Checker *c, Node *n, const char *found,
                      const char *word)
{
    if (found != NULL && !same(found, "truth"))
        say_error(c, n, join(join("the condition of ", word),
                             " must be a comparison"));
}

static void do_declare(Checker *c, Node *n)
{
    Symbol *s = declare(c, n, n->name, "scalar", n->datatype, 1);
    n->symbol = s;
    if (n->value != NULL) {
        store(c, n, n->datatype, expression(c, n->value), n->name);
        fits(c, n->value, n->datatype);
        if (s != NULL)
            s->assigned = 1;
    }
}

static void do_array(Checker *c, Node *n)
{
    int length = (int)n->number;
    if (length < 1) {
        say_error(c, n, join(n->name, " must have at least one element"));
        length = 1;
    }
    n->symbol = declare(c, n, n->name, "array", n->datatype, length);
}

static void do_set(Checker *c, Node *n)
{
    Symbol *s = find(c, n->name);
    if (s == NULL) {
        say_error(c, n, join(n->name, " is not declared"));
        expression(c, n->value);
        return;
    }
    if (same(s->kind, "array"))
        say_error(c, n, join(join(join(n->name, " is an array, use "),
                                  n->name), "[index]"));
    n->symbol = s;
    store(c, n, s->datatype, expression(c, n->value), n->name);
    fits(c, n->value, s->datatype);
    s->assigned = 1;
}

static void do_set_item(Checker *c, Node *n)
{
    Symbol *s = find(c, n->name);
    if (s == NULL) {
        say_error(c, n, join(n->name, " is not declared"));
        expression(c, n->index);
        expression(c, n->value);
        return;
    }
    if (!same(s->kind, "array"))
        say_error(c, n, join(n->name, " is not an array"));
    n->symbol = s;
    check_index(c, s, n->index);
    store(c, n, s->datatype, expression(c, n->value), n->name);
    s->assigned = 1;
}

static void do_print(Checker *c, Node *n)
{
    int i;
    for (i = 0; i < n->body->count; i++) {
        Node *item = at(n->body, i);
        if (same(item->kind, "Text"))
            item->type = copy_text("text");
        else
            expression(c, item);
    }
}

static void statement(Checker *c, Node *n)
{
    if (same(n->kind, "Declare"))
        do_declare(c, n);
    else if (same(n->kind, "Array"))
        do_array(c, n);
    else if (same(n->kind, "Set"))
        do_set(c, n);
    else if (same(n->kind, "SetItem"))
        do_set_item(c, n);
    else if (same(n->kind, "If")) {
        condition(c, n, expression(c, n->test), "agar");
        do_block(c, n->yes);
        if (n->no != NULL)
            do_block(c, n->no);
    } else if (same(n->kind, "While")) {
        condition(c, n, expression(c, n->test), "jabtak");
        c->depth++;
        do_block(c, n->yes);
        c->depth--;
    } else if (same(n->kind, "Break")) {
        if (c->depth == 0)
            say_error(c, n, "nikal is only allowed inside jabtak");
    } else if (same(n->kind, "Print"))
        do_print(c, n);
    else if (same(n->kind, "Block"))
        do_block(c, n);
}

static const char *read_name(Checker *c, Node *n)
{
    Symbol *s = find(c, n->name);
    if (s == NULL) {
        say_error(c, n, join(n->name, " is not declared"));
        return NULL;
    }
    if (same(s->kind, "array")) {
        say_error(c, n, join(join(join(n->name, " is an array, use "),
                                  n->name), "[index]"));
        return NULL;
    }
    if (!s->assigned)
        say_warning(c, n, join(n->name,
                               " is used before it is given a value"));
    n->symbol = s;
    return s->datatype;
}

static const char *read_item(Checker *c, Node *n)
{
    Symbol *s = find(c, n->name);
    if (s == NULL) {
        say_error(c, n, join(n->name, " is not declared"));
        expression(c, n->index);
        return NULL;
    }
    if (!same(s->kind, "array")) {
        say_error(c, n, join(n->name, " is not an array"));
        expression(c, n->index);
        return NULL;
    }
    n->symbol = s;
    check_index(c, s, n->index);
    return s->datatype;
}

static const char *read_binary(Checker *c, Node *n)
{
    const char *left = expression(c, n->left);
    const char *right = expression(c, n->right);

    if (same(n->op, "aur") || same(n->op, "ya")) {
        if (left != NULL && !same(left, "truth"))
            say_error(c, n->left,
                      join(n->op, " needs a comparison on the left"));
        if (right != NULL && !same(right, "truth"))
            say_error(c, n->right,
                      join(n->op, " needs a comparison on the right"));
        return "truth";
    }

    if (left == NULL || right == NULL)
        return NULL;

    if (!is_number_type(left) && !same(left, "number")) {
        say_error(c, n, join(n->op, " needs numbers"));
        return NULL;
    }
    if (!is_number_type(right) && !same(right, "number")) {
        say_error(c, n, join(n->op, " needs numbers"));
        return NULL;
    }

    if (same(n->op, "=") || same(n->op, "!=") || same(n->op, "<")
        || same(n->op, "<=") || same(n->op, ">") || same(n->op, ">="))
        return "truth";

    if (same(n->op, "%")) {
        int ok_left = is_whole_type(left) || same(left, "number");
        int ok_right = is_whole_type(right) || same(right, "number");
        if (!ok_left || !ok_right) {
            say_error(c, n, "% needs whole numbers");
            return NULL;
        }
    }

    if (same(n->op, "/") || same(n->op, "%"))
        if (same(n->right->kind, "Number") && n->right->number == 0)
            say_error(c, n, "division by zero");

    return common(left, right);
}

static const char *work_out(Checker *c, Node *n)
{
    if (same(n->kind, "Number"))
        return "number";
    if (same(n->kind, "RealNumber"))
        return "real";
    if (same(n->kind, "Character"))
        return "char";
    if (same(n->kind, "Text"))
        return "text";
    if (same(n->kind, "Name"))
        return read_name(c, n);
    if (same(n->kind, "Item"))
        return read_item(c, n);
    if (same(n->kind, "Negate")) {
        const char *found = expression(c, n->value);
        if (found == NULL)
            return NULL;
        if (same(found, "number"))
            return "number";
        if (!is_number_type(found)) {
            say_error(c, n, "minus needs a number");
            return NULL;
        }
        return same(found, "char") ? "int16" : found;
    }
    if (same(n->kind, "Not")) {
        const char *found = expression(c, n->value);
        if (found != NULL && !same(found, "truth"))
            say_error(c, n, "nahi needs a comparison");
        return "truth";
    }
    return read_binary(c, n);
}

static const char *expression(Checker *c, Node *n)
{
    const char *found = work_out(c, n);
    n->type = found == NULL ? NULL : copy_text(found);
    return found;
}

Checker *check(Node *tree, List *errors)
{
    Checker *c = mem(sizeof(Checker));
    int i;

    c->errors = errors;
    c->warnings = new_list();
    c->scopes = new_list();
    c->table = new_list();
    c->used = new_list();
    c->offset = 0;
    c->depth = 0;
    add(c->scopes, new_list());

    for (i = 0; i < tree->body->count; i++)
        statement(c, at(tree->body, i));
    return c;
}

void write_symbols(Checker *c, const char *path)
{
    FILE *out = fopen(path, "w");
    int i;

    if (out == NULL)
        return;
    fprintf(out, "NAME , KIND , TYPE , LENGTH , WIDTH , OFFSET , SCOPE ,"
                 " LINE\n");
    fprintf(out, "-------------------------------------------------------"
                 "------\n");
    for (i = 0; i < c->table->count; i++) {
        Symbol *s = at(c->table, i);
        fprintf(out, "%s , %s , %s , %d , %d , %d , %d , %d\n",
                s->name, s->kind, s->datatype, s->length,
                width_of(s->datatype) * s->length, s->offset,
                s->scope, s->line);
    }
    fprintf(out, "-------------------------------------------------------"
                 "------\n");
    fprintf(out, "total symbols = %d\n", c->table->count);
    fprintf(out, "total bytes = %d\n", c->offset);
    fclose(out);
}
