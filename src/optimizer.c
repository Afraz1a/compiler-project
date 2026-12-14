#include <stdio.h>
#include <string.h>

#include "optimizer.h"

/* kept in alphabetical order so the report always reads the same way */
static const char *counter_names[COUNTERS] = {
    "copies joined up",
    "copies propagated",
    "dead instructions",
    "folded constants",
    "jumps removed",
    "labels removed",
    "simplified",
    "unreachable instructions"
};

enum {
    JOINED, PROPAGATED, DEAD, FOLDED, JUMPS, LABELS, SIMPLIFIED,
    UNREACHABLE
};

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

static int ends_block(const char *op)
{
    return same(op, "goto") || same(op, "iffalse") || same(op, "iftrue")
        || same(op, "stop");
}

/* Which of the two arguments does this instruction read. Bit 1 is the
   first argument, bit 2 the second. Getting this right is what makes
   every pass below safe. */
static int reads(Quad *q)
{
    if (same(q->op, "copy"))
        return 1;
    if (is_arith(q->op) || is_compare(q->op))
        return 3;
    if (same(q->op, "neg") || same(q->op, "not"))
        return 1;
    if (same(q->op, "load"))
        return 2;              /* the first argument is the array */
    if (same(q->op, "store"))
        return 3;
    if (same(q->op, "iffalse") || same(q->op, "iftrue")
        || same(q->op, "write"))
        return 1;
    return 0;
}

static char *defines(Quad *q)
{
    if (same(q->op, "copy") || same(q->op, "neg") || same(q->op, "not")
        || same(q->op, "load") || is_arith(q->op) || is_compare(q->op))
        return q->r;
    return NULL;
}

static int fold(const char *op, long long x, long long y, long long *out)
{
    if (same(op, "add")) *out = x + y;
    else if (same(op, "sub")) *out = x - y;
    else if (same(op, "mul")) *out = x * y;
    else if (same(op, "div")) {
        if (y == 0) return 0;
        *out = x / y;
    } else if (same(op, "mod")) {
        if (y == 0) return 0;
        *out = x % y;
    }
    else if (same(op, "lt")) *out = x < y;
    else if (same(op, "le")) *out = x <= y;
    else if (same(op, "gt")) *out = x > y;
    else if (same(op, "ge")) *out = x >= y;
    else if (same(op, "eq")) *out = x == y;
    else if (same(op, "ne")) *out = x != y;
    else return 0;
    return 1;
}

static void become_copy(Quad *q, const char *value)
{
    q->op = copy_text("copy");
    q->a = copy_text(value);
    q->b = copy_text("-");
}

/* a tiny table of what each name is known to hold inside one block */
typedef struct {
    List *keys;
    List *values;
} Known;

static char *known_get(Known *k, const char *key)
{
    int i;
    for (i = 0; i < k->keys->count; i++)
        if (same(key, (char *)at(k->keys, i)))
            return at(k->values, i);
    return NULL;
}

static void known_drop(Known *k, const char *name)
{
    int i = 0;
    while (i < k->keys->count) {
        char *key = at(k->keys, i);
        char *value = at(k->values, i);
        if (same(key, name) || same(value, name)) {
            int j;
            for (j = i; j < k->keys->count - 1; j++) {
                put(k->keys, j, at(k->keys, j + 1));
                put(k->values, j, at(k->values, j + 1));
            }
            k->keys->count--;
            k->values->count--;
        } else {
            i++;
        }
    }
}

static void known_set(Known *k, const char *key, const char *value)
{
    add(k->keys, copy_text(key));
    add(k->values, copy_text(value));
}

/* Optimizer 1: everything that is safe inside one basic block. */
static void blocks_pass(Result *r)
{
    int start = 0;
    int i;

    while (start < r->code->count) {
        int end = start + 1;
        Known known;
        known.keys = new_list();
        known.values = new_list();

        while (end < r->code->count) {
            Quad *q = at(r->code, end);
            Quad *before = at(r->code, end - 1);
            if (same(q->op, "label") || ends_block(before->op))
                break;
            end++;
        }

        for (i = start; i < end; i++) {
            Quad *q = at(r->code, i);
            int what = reads(q);
            char *target;

            if ((what & 1) != 0) {
                char *found = known_get(&known, q->a);
                if (found != NULL) {
                    q->a = copy_text(found);
                    r->counts[PROPAGATED]++;
                }
            }
            if ((what & 2) != 0) {
                char *found = known_get(&known, q->b);
                if (found != NULL) {
                    q->b = copy_text(found);
                    r->counts[PROPAGATED]++;
                }
            }

            /* fold a minus or a not in front of a plain number */
            if (same(q->op, "neg") && is_whole_number(q->a)) {
                become_copy(q, from_number(-to_number(q->a)));
                r->counts[FOLDED]++;
            } else if (same(q->op, "not") && is_whole_number(q->a)) {
                become_copy(q, to_number(q->a) != 0 ? "0" : "1");
                r->counts[FOLDED]++;
            } else if ((is_arith(q->op) || is_compare(q->op))
                       && is_whole_number(q->a)
                       && is_whole_number(q->b)) {
                long long value;
                if (fold(q->op, to_number(q->a), to_number(q->b),
                         &value)) {
                    become_copy(q, from_number(value));
                    r->counts[FOLDED]++;
                }
            }

            /* the rules of arithmetic */
            if (is_arith(q->op)) {
                const char *keep = NULL;
                if (same(q->op, "add") && same(q->b, "0")) keep = q->a;
                else if (same(q->op, "add") && same(q->a, "0")) keep = q->b;
                else if (same(q->op, "sub") && same(q->b, "0")) keep = q->a;
                else if (same(q->op, "mul") && same(q->b, "1")) keep = q->a;
                else if (same(q->op, "mul") && same(q->a, "1")) keep = q->b;
                else if (same(q->op, "mul")
                         && (same(q->a, "0") || same(q->b, "0")))
                    keep = "0";
                else if (same(q->op, "div") && same(q->b, "1")) keep = q->a;
                if (keep != NULL) {
                    become_copy(q, keep);
                    r->counts[SIMPLIFIED]++;
                }
            }

            target = defines(q);
            if (target != NULL) {
                known_drop(&known, target);
                if (same(q->op, "copy") && !same(q->a, target))
                    known_set(&known, target, q->a);
            }
        }

        start = end;
    }
}

/* Optimizer 2, first part: `add i 1 t` then `copy t - i` becomes
   `add i 1 i`, when the temporary is read nowhere else. */
static void coalesce_pass(Result *r, List *variables)
{
    List *kept = new_list();
    int i, j;

    for (i = 0; i + 1 < r->code->count; i++) {
        Quad *here = at(r->code, i);
        Quad *after = at(r->code, i + 1);
        char *target = defines(here);
        int seen = 0;

        if (target == NULL)
            continue;
        for (j = 0; j < variables->count; j++)
            if (same(target, (char *)at(variables, j)))
                break;
        if (j < variables->count)
            continue;
        if (!same(after->op, "copy") || !same(after->a, target))
            continue;

        for (j = 0; j < r->code->count; j++) {
            Quad *q = at(r->code, j);
            int what = reads(q);
            if ((what & 1) != 0 && same(q->a, target))
                seen++;
            if ((what & 2) != 0 && same(q->b, target))
                seen++;
        }
        if (seen != 1)
            continue;

        here->r = copy_text(after->r);
        after->op = copy_text("gone");
        r->counts[JOINED]++;
    }

    for (i = 0; i < r->code->count; i++) {
        Quad *q = at(r->code, i);
        if (!same(q->op, "gone"))
            add(kept, q);
    }
    r->code = kept;
}

/* Optimizer 2: throw away what nothing reads. */
static void dead_pass(Result *r, List *variables)
{
    List *kept = new_list();
    List *used = new_list();
    int i, j;

    for (i = 0; i < r->code->count; i++) {
        Quad *q = at(r->code, i);
        int what = reads(q);
        if ((what & 1) != 0)
            add(used, q->a);
        if ((what & 2) != 0)
            add(used, q->b);
        if (same(q->op, "store"))
            add(used, q->r);
        if (same(q->op, "load"))
            add(used, q->a);
    }

    for (i = 0; i < r->code->count; i++) {
        Quad *q = at(r->code, i);
        char *target = defines(q);
        int alive = 0;

        if (target == NULL || same(q->op, "div") || same(q->op, "mod"))
            alive = 1;
        if (!alive)
            for (j = 0; j < used->count; j++)
                if (same(target, (char *)at(used, j))) {
                    alive = 1;
                    break;
                }
        if (!alive)
            for (j = 0; j < variables->count; j++)
                if (same(target, (char *)at(variables, j))) {
                    alive = 1;
                    break;
                }
        if (alive)
            add(kept, q);
        else
            r->counts[DEAD]++;
    }
    r->code = kept;
}

static void unreachable_pass(Result *r)
{
    List *kept = new_list();
    int dropping = 0;
    int i;

    for (i = 0; i < r->code->count; i++) {
        Quad *q = at(r->code, i);
        if (same(q->op, "label"))
            dropping = 0;
        if (dropping) {
            r->counts[UNREACHABLE]++;
            continue;
        }
        add(kept, q);
        if (same(q->op, "goto") || same(q->op, "stop"))
            dropping = 1;
    }
    r->code = kept;
}

static void jump_pass(Result *r)
{
    List *kept = new_list();
    List *wanted = new_list();
    int i, j;

    for (i = 0; i < r->code->count; i++) {
        Quad *q = at(r->code, i);
        Quad *after = i + 1 < r->code->count ? at(r->code, i + 1) : NULL;
        if (same(q->op, "goto") && after != NULL
            && same(after->op, "label") && same(after->a, q->a)) {
            r->counts[JUMPS]++;
            continue;
        }
        add(kept, q);
    }
    r->code = kept;

    for (i = 0; i < r->code->count; i++) {
        Quad *q = at(r->code, i);
        if (same(q->op, "goto"))
            add(wanted, q->a);
        if (same(q->op, "iffalse") || same(q->op, "iftrue"))
            add(wanted, q->b);
    }
    kept = new_list();
    for (i = 0; i < r->code->count; i++) {
        Quad *q = at(r->code, i);
        int keep = 1;
        if (same(q->op, "label")) {
            keep = 0;
            for (j = 0; j < wanted->count; j++)
                if (same(q->a, (char *)at(wanted, j))) {
                    keep = 1;
                    break;
                }
        }
        if (keep)
            add(kept, q);
        else
            r->counts[LABELS]++;
    }
    r->code = kept;
}

static char *picture(List *code)
{
    Text *t = new_text();
    int i;
    for (i = 0; i < code->count; i++) {
        Quad *q = at(code, i);
        add_text(t, q->op);
        add_text(t, " ");
        add_text(t, q->a);
        add_text(t, " ");
        add_text(t, q->b);
        add_text(t, " ");
        add_text(t, q->r);
        add_text(t, "\n");
    }
    return t->text;
}

Result *optimize(List *code)
{
    Result *r = mem(sizeof(Result));
    List *variables = new_list();
    List *copy = new_list();
    int i, round;

    for (i = 0; i < code->count; i++) {
        Quad *q = at(code, i);
        add(copy, new_quad(q->op, q->a, q->b, q->r));
        if (same(q->op, "alloc"))
            add(variables, q->r);
    }

    r->code = copy;
    r->before = code->count;
    for (i = 0; i < COUNTERS; i++)
        r->counts[i] = 0;

    for (round = 0; round < 5; round++) {
        char *was = picture(r->code);
        blocks_pass(r);
        coalesce_pass(r, variables);
        dead_pass(r, variables);
        unreachable_pass(r);
        jump_pass(r);
        if (same(was, picture(r->code)))
            break;
    }

    r->after = r->code->count;
    return r;
}

void write_report(Result *r, const char *path)
{
    FILE *out = fopen(path, "w");
    int i;

    if (out == NULL)
        return;
    fprintf(out, "WHAT WAS DONE , HOW MANY\n");
    fprintf(out, "-----------------------------------\n");
    for (i = 0; i < COUNTERS; i++)
        fprintf(out, "%s , %d\n", counter_names[i], r->counts[i]);
    fprintf(out, "-----------------------------------\n");
    fprintf(out, "instructions before = %d\n", r->before);
    fprintf(out, "instructions after = %d\n", r->after);
    fclose(out);
}
