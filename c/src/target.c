#include <stdio.h>
#include <string.h>

#include "target.h"

/* The three printing routines are written into every program, so the
   assembly is complete on its own and can be run as it stands. */
static const char *routines[] = {
    "print_int proc",
    "    push bx",
    "    push cx",
    "    push dx",
    "    mov cx, 0",
    "    mov bx, 10",
    "    cmp ax, 0",
    "    jge pi_digits",
    "    push ax",
    "    mov dl, '-'",
    "    mov ah, 2",
    "    int 21h",
    "    pop ax",
    "    neg ax",
    "pi_digits:",
    "    mov dx, 0",
    "    div bx",
    "    push dx",
    "    inc cx",
    "    cmp ax, 0",
    "    jne pi_digits",
    "pi_write:",
    "    pop dx",
    "    add dl, '0'",
    "    mov ah, 2",
    "    int 21h",
    "    loop pi_write",
    "    pop dx",
    "    pop cx",
    "    pop bx",
    "    ret",
    "print_int endp",
    "",
    "print_str proc",
    "    mov ah, 9",
    "    int 21h",
    "    ret",
    "print_str endp",
    "",
    "print_nl proc",
    "    mov dl, 13",
    "    mov ah, 2",
    "    int 21h",
    "    mov dl, 10",
    "    mov ah, 2",
    "    int 21h",
    "    ret",
    "print_nl endp",
    NULL
};

typedef struct {
    List *code;
    List *names;      /* every variable and temporary, in order */
    List *lengths;    /* how many elements each one has */
    List *types;      /* the type of each one */
    List *texts;      /* the strings that get printed */
    List *out;
    List *skipped;
    int marks;
} Maker;

static int is_text_value(const char *x)
{
    return x[0] == '"';
}

static int is_char_value(const char *x)
{
    return x[0] == '\'';
}

static int is_real_text(const char *x)
{
    return strchr(x, '.') != NULL && (x[0] == '-' || (x[0] >= '0' && x[0] <= '9'));
}

static int find_name(Maker *m, const char *name)
{
    int i;
    for (i = 0; i < m->names->count; i++)
        if (same(name, (char *)at(m->names, i)))
            return i;
    return -1;
}

static const char *type_of(Maker *m, const char *x)
{
    int i = find_name(m, x);
    if (i >= 0)
        return at(m->types, i);
    if (is_char_value(x))
        return "char";
    if (is_real_text(x))
        return "real";
    return "int32";
}

static int is_arith(const char *op)
{
    return same(op, "add") || same(op, "sub") || same(op, "mul")
        || same(op, "div") || same(op, "mod");
}

static int is_compare(const char *op)
{
    return same(op, "lt") || same(op, "le") || same(op, "gt")
        || same(op, "ge") || same(op, "eq") || same(op, "ne");
}

static const char *jump_for(const char *op)
{
    if (same(op, "lt")) return "jl";
    if (same(op, "le")) return "jle";
    if (same(op, "gt")) return "jg";
    if (same(op, "ge")) return "jge";
    if (same(op, "eq")) return "je";
    if (same(op, "ne")) return "jne";
    return NULL;
}

static int needs_8087(Maker *m, Quad *q)
{
    if (is_arith(q->op) || is_compare(q->op))
        return same(type_of(m, q->a), "real")
            || same(type_of(m, q->b), "real");
    if (same(q->op, "copy") || same(q->op, "neg"))
        return same(type_of(m, q->a), "real");
    return 0;
}

static void remember(Maker *m, const char *name, const char *datatype,
                     int length)
{
    int *how_many = mem(sizeof(int));
    *how_many = length;
    add(m->names, copy_text(name));
    add(m->types, copy_text(datatype));
    add(m->lengths, how_many);
}

static void analyse(Maker *m)
{
    int i, j;

    for (i = 0; i < m->code->count; i++) {
        Quad *q = at(m->code, i);

        if (same(q->op, "alloc")) {
            remember(m, q->r, q->a, (int)to_number(q->b));
            continue;
        }
        if (same(q->op, "write") && is_text_value(q->a)) {
            int seen = 0;
            for (j = 0; j < m->texts->count; j++)
                if (same(q->a, (char *)at(m->texts, j)))
                    seen = 1;
            if (!seen)
                add(m->texts, q->a);
        }
        if (same(q->op, "copy") || same(q->op, "neg")
            || same(q->op, "load") || same(q->op, "not")
            || is_arith(q->op) || is_compare(q->op)) {
            if (find_name(m, q->r) < 0) {
                const char *kind = "int32";
                if (same(q->op, "copy") || same(q->op, "neg"))
                    kind = type_of(m, q->a);
                if (same(q->op, "load"))
                    kind = type_of(m, q->a);
                if (is_arith(q->op) && needs_8087(m, q))
                    kind = "real";
                remember(m, q->r, kind, 1);
            }
        }
    }
}

static void say(Maker *m, const char *text)
{
    add(m->out, join("    ", text));
}

static void load(Maker *m, const char *x, const char *reg)
{
    say(m, join(join("mov ", reg), join(", ", x)));
}

static void answer(Maker *m, const char *jump, const char *r)
{
    char *yes = join("yes", from_number(m->marks));
    char *done = join("done", from_number(m->marks));
    m->marks++;

    say(m, join(join(jump, " "), yes));
    say(m, "mov ax, 0");
    say(m, join("jmp ", done));
    add(m->out, join(yes, ":"));
    say(m, "mov ax, 1");
    add(m->out, join(done, ":"));
    say(m, join(join("mov ", r), ", ax"));
}

static void one(Maker *m, Quad *q)
{
    const char *op = q->op;

    if (same(op, "copy")) {
        load(m, q->a, "ax");
        say(m, join(join("mov ", q->r), ", ax"));
    } else if (same(op, "add") || same(op, "sub") || same(op, "mul")) {
        load(m, q->a, "ax");
        load(m, q->b, "bx");
        if (same(op, "add")) say(m, "add ax, bx");
        else if (same(op, "sub")) say(m, "sub ax, bx");
        else say(m, "imul bx");
        say(m, join(join("mov ", q->r), ", ax"));
    } else if (same(op, "div") || same(op, "mod")) {
        load(m, q->a, "ax");
        say(m, "cwd");
        load(m, q->b, "bx");
        say(m, "idiv bx");
        say(m, join(join("mov ", q->r), same(op, "div") ? ", ax" : ", dx"));
    } else if (same(op, "neg")) {
        load(m, q->a, "ax");
        say(m, "neg ax");
        say(m, join(join("mov ", q->r), ", ax"));
    } else if (same(op, "not")) {
        load(m, q->a, "ax");
        say(m, "cmp ax, 0");
        answer(m, "je", q->r);
    } else if (is_compare(op)) {
        load(m, q->a, "ax");
        load(m, q->b, "bx");
        say(m, "cmp ax, bx");
        answer(m, jump_for(op), q->r);
    } else if (same(op, "load")) {
        load(m, q->b, "bx");
        say(m, "add bx, bx");
        say(m, join(join("mov ax, [", q->a), " + bx]"));
        say(m, join(join("mov ", q->r), ", ax"));
    } else if (same(op, "store")) {
        load(m, q->a, "bx");
        say(m, "add bx, bx");
        load(m, q->b, "ax");
        say(m, join(join("mov [", q->r), " + bx], ax"));
    } else if (same(op, "label")) {
        add(m->out, join(q->a, ":"));
    } else if (same(op, "goto")) {
        say(m, join("jmp ", q->a));
    } else if (same(op, "iffalse") || same(op, "iftrue")) {
        load(m, q->a, "ax");
        say(m, "cmp ax, 0");
        say(m, join(same(op, "iffalse") ? "je " : "jne ", q->b));
    } else if (same(op, "write")) {
        if (is_text_value(q->a)) {
            int i;
            for (i = 0; i < m->texts->count; i++)
                if (same(q->a, (char *)at(m->texts, i)))
                    break;
            say(m, join("mov dx, offset msg", from_number(i)));
            say(m, "call print_str");
        } else if (same(type_of(m, q->a), "char")) {
            load(m, q->a, "ax");
            say(m, "mov dl, al");
            say(m, "mov ah, 2");
            say(m, "int 21h");
        } else {
            load(m, q->a, "ax");
            say(m, "call print_int");
        }
    } else if (same(op, "line")) {
        say(m, "call print_nl");
    } else if (same(op, "stop")) {
        say(m, "mov ah, 4ch");
        say(m, "int 21h");
    }
}

/* Code Gen 2: drop a load of something the register already holds.
   What a register holds is forgotten at a label and at a jump, because
   the next instruction may be reached from somewhere else. */
static int starts_with(const char *text, const char *head)
{
    return strncmp(text, head, strlen(head)) == 0;
}

static List *peephole(List *lines, int *removed)
{
    List *out = new_list();
    char *in_ax = NULL;
    char *in_bx = NULL;
    int i;

    *removed = 0;
    for (i = 0; i < lines->count; i++) {
        char *line = at(lines, i);
        const char *body = line;
        while (*body == ' ')
            body++;

        if (body[0] == '\0') {
            add(out, line);
            continue;
        }
        if (body[strlen(body) - 1] == ':') {
            in_ax = NULL;
            in_bx = NULL;
            add(out, line);
            continue;
        }

        if (starts_with(body, "mov ")) {
            const char *rest = body + 4;
            const char *comma = strstr(rest, ", ");
            char *left = copy_part(rest, (int)(comma - rest));
            char *right = copy_text(comma + 2);

            if (same(left, "ax") && in_ax != NULL && same(in_ax, right)) {
                (*removed)++;
                continue;
            }
            if (same(left, "bx") && in_bx != NULL && same(in_bx, right)) {
                (*removed)++;
                continue;
            }
            if (same(left, "ax"))
                in_ax = right;
            else if (same(left, "bx"))
                in_bx = right;
            else if (same(right, "ax"))
                in_ax = left;
            else if (same(right, "bx"))
                in_bx = left;
            else {
                if (in_ax != NULL && same(in_ax, left))
                    in_ax = NULL;
                if (in_bx != NULL && same(in_bx, left))
                    in_bx = NULL;
            }
            add(out, line);
            continue;
        }

        if (starts_with(body, "add bx, bx")) {
            in_bx = NULL;
        } else if (body[0] == 'j' || starts_with(body, "call")
                   || starts_with(body, "loop")
                   || starts_with(body, "ret")
                   || starts_with(body, "int")) {
            in_ax = NULL;
            in_bx = NULL;
        } else if (starts_with(body, "add") || starts_with(body, "sub")
                   || starts_with(body, "imul")
                   || starts_with(body, "idiv")
                   || starts_with(body, "div")
                   || starts_with(body, "cwd")
                   || starts_with(body, "neg")
                   || starts_with(body, "inc")
                   || starts_with(body, "pop")
                   || starts_with(body, "push")) {
            in_ax = NULL;
            in_bx = NULL;
        }
        add(out, line);
    }
    return out;
}

Assembly *make_target(List *code, int smart)
{
    Maker m;
    Assembly *result = mem(sizeof(Assembly));
    int i;

    m.code = code;
    m.names = new_list();
    m.lengths = new_list();
    m.types = new_list();
    m.texts = new_list();
    m.out = new_list();
    m.skipped = new_list();
    m.marks = 0;

    analyse(&m);

    add(m.out, copy_text("org 100h"));

    for (i = 0; i < code->count; i++) {
        Quad *q = at(code, i);
        if (same(q->op, "alloc"))
            continue;
        if (needs_8087(&m, q)) {
            Text *t = new_text();
            add_text(t, q->op);
            add_text(t, " , ");
            add_text(t, q->a);
            add_text(t, " , ");
            add_text(t, q->b);
            add_text(t, " , ");
            add_text(t, q->r);
            add(m.skipped, t->text);
            continue;
        }
        add(m.out, copy_text(""));
        one(&m, q);
    }

    add(m.out, copy_text(""));
    for (i = 0; routines[i] != NULL; i++)
        add(m.out, copy_text(routines[i]));
    add(m.out, copy_text(""));

    for (i = 0; i < m.names->count; i++) {
        char *name = at(m.names, i);
        int length = *(int *)at(m.lengths, i);
        char line[128];
        if (length > 1)
            sprintf(line, "%-10s dw %d dup(0)", name, length);
        else
            sprintf(line, "%-10s dw 0", name);
        add(m.out, copy_text(line));
    }
    for (i = 0; i < m.texts->count; i++) {
        char *text = at(m.texts, i);
        char *body = copy_part(text + 1, (int)strlen(text) - 2);
        Text *line = new_text();
        char head[32];
        sprintf(head, "msg%d", i);
        {
            char pad[64];
            sprintf(pad, "%-10s db '", head);
            add_text(line, pad);
        }
        add_text(line, body);
        add_text(line, "$'");
        add(m.out, line->text);
    }

    result->lines = m.out;
    result->skipped = m.skipped;
    result->removed = 0;
    if (smart)
        result->lines = peephole(m.out, &result->removed);
    return result;
}

void write_target(Assembly *a, const char *path)
{
    FILE *out = fopen(path, "w");
    int i;

    if (out == NULL)
        return;
    for (i = 0; i < a->lines->count; i++)
        fprintf(out, "%s\n", (char *)at(a->lines, i));
    fclose(out);
}
