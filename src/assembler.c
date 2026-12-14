#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "assembler.h"

#define START 0x100

typedef struct {
    List *names;     /* every label and variable */
    List *spots;     /* where each one is */
    char *trouble;
} Asm;

static const char *reg16[] = {"ax", "cx", "dx", "bx", NULL};
static const char *reg8[] = {"al", "cl", "dl", "bl", "ah", "ch", "dh",
                             "bh", NULL};

static int which(const char **table, const char *name)
{
    int i;
    for (i = 0; table[i] != NULL; i++)
        if (same(name, table[i]))
            return i;
    return -1;
}

/* the short jumps, and the opposite of each one */
static const char *jump_names[] = {"je", "jne", "jl", "jge", "jle",
                                   "jg", NULL};
static const int jump_codes[] = {0x74, 0x75, 0x7C, 0x7D, 0x7E, 0x7F};
static const char *jump_opposite[] = {"jne", "je", "jge", "jl", "jg",
                                      "jle"};

static int jump_index(const char *name)
{
    return which(jump_names, name);
}

static char *trim(const char *line)
{
    int start = 0, end = (int)strlen(line);
    while (line[start] == ' ' || line[start] == '\t')
        start++;
    while (end > start && (line[end - 1] == ' ' || line[end - 1] == '\t'))
        end--;
    return copy_part(line + start, end - start);
}

static int head_and_rest(const char *body, char **head, char **rest)
{
    const char *space = strchr(body, ' ');
    if (space == NULL) {
        *head = copy_text(body);
        *rest = copy_text("");
        return 0;
    }
    *head = copy_part(body, (int)(space - body));
    *rest = trim(space);
    return 1;
}

static int ends_with(const char *text, const char *tail)
{
    size_t n = strlen(text), m = strlen(tail);
    return n >= m && strcmp(text + n - m, tail) == 0;
}

static int is_data_line(const char *body)
{
    char *head, *rest;
    head_and_rest(body, &head, &rest);
    return strncmp(rest, "dw ", 3) == 0 || strncmp(rest, "db ", 3) == 0;
}

static int is_hex_number(const char *text)
{
    int i;
    size_t n = strlen(text);
    if (n < 2 || (text[n - 1] != 'h' && text[n - 1] != 'H'))
        return 0;
    for (i = 0; i < (int)n - 1; i++)
        if (!((text[i] >= '0' && text[i] <= '9')
              || (text[i] >= 'a' && text[i] <= 'f')
              || (text[i] >= 'A' && text[i] <= 'F')))
            return 0;
    return 1;
}

static long value_of_number(const char *text)
{
    if (is_hex_number(text))
        return strtol(text, NULL, 16);
    return (long)to_number(text);
}

static int looks_like_number(const char *text)
{
    return is_whole_number(text) || is_hex_number(text);
}

static int looks_like_char(const char *text)
{
    return strlen(text) == 3 && text[0] == '\'' && text[2] == '\'';
}

/* split "a, b" into its two halves */
static void two_parts(const char *rest, char **left, char **right)
{
    const char *comma = strchr(rest, ',');
    if (comma == NULL) {
        *left = copy_text(rest);
        *right = copy_text("");
        return;
    }
    *left = trim(copy_part(rest, (int)(comma - rest)));
    *right = trim(comma + 1);
}

static int text_length(const char *tail)
{
    return (int)strlen(tail) - 2;   /* the quotes do not count */
}

static int size_of_mov(const char *left, const char *right)
{
    if (which(reg8, left) >= 0)
        return 2;
    if (which(reg16, left) >= 0) {
        if (strncmp(right, "offset ", 7) == 0 || looks_like_number(right)
            || looks_like_char(right))
            return 3;
        if (right[0] == '[')
            return strchr(right, '+') != NULL ? 4
                : (same(left, "ax") ? 3 : 4);
        return same(left, "ax") ? 3 : 4;
    }
    if (left[0] == '[')
        return 4;
    return same(right, "ax") ? 3 : 4;
}

static int size_of(Asm *a, const char *body)
{
    char *head, *rest, *left, *right;

    if (ends_with(body, ":") || ends_with(body, " proc")
        || ends_with(body, " endp") || same(body, "org 100h"))
        return 0;

    if (is_data_line(body)) {
        char *kind, *tail;
        head_and_rest(body, &head, &rest);
        head_and_rest(rest, &kind, &tail);
        if (same(kind, "db"))
            return text_length(tail);
        if (strstr(tail, "dup(") != NULL)
            return 2 * (int)value_of_number(tail);
        return 2;
    }

    head_and_rest(body, &head, &rest);
    two_parts(rest, &left, &right);

    if (same(head, "mov"))
        return size_of_mov(left, right);
    if (same(head, "add") || same(head, "sub") || same(head, "cmp")) {
        if (same(head, "add") && which(reg8, left) >= 0)
            return 3;
        return which(reg16, right) >= 0 ? 2 : 3;
    }
    if (same(head, "imul") || same(head, "idiv") || same(head, "div")
        || same(head, "neg"))
        return 2;
    if (same(head, "cwd") || same(head, "inc") || same(head, "push")
        || same(head, "pop") || same(head, "ret"))
        return same(head, "cwd") || same(head, "inc")
            || same(head, "push") || same(head, "pop")
            || same(head, "ret") ? (same(head, "cwd") ? 1 : 1) : 1;
    if (same(head, "int"))
        return 2;
    if (same(head, "jmp") || same(head, "call"))
        return 3;
    if (jump_index(head) >= 0)
        return 5;
    if (same(head, "loop"))
        return 2;

    a->trouble = join("cannot assemble: ", body);
    return 0;
}

static long spot_of(Asm *a, const char *name)
{
    int i;
    for (i = 0; i < a->names->count; i++)
        if (same(name, (char *)at(a->names, i)))
            return *(long *)at(a->spots, i);
    a->trouble = join("unknown name: ", name);
    return 0;
}

static long operand_value(Asm *a, const char *text)
{
    if (looks_like_number(text))
        return value_of_number(text);
    if (looks_like_char(text))
        return (unsigned char)text[1];
    if (strncmp(text, "offset ", 7) == 0)
        return spot_of(a, trim(text + 7));
    return spot_of(a, text);
}

static void put_word(Bytes *out, long value)
{
    add_byte(out, (int)(value & 0xFF));
    add_byte(out, (int)((value >> 8) & 0xFF));
}

static void do_mov(Asm *a, Bytes *out, const char *left,
                   const char *right)
{
    if (which(reg8, left) >= 0) {
        if (which(reg8, right) >= 0) {
            add_byte(out, 0x88);
            add_byte(out, 0xC0 | (which(reg8, right) << 3)
                     | which(reg8, left));
            return;
        }
        add_byte(out, 0xB0 + which(reg8, left));
        add_byte(out, (int)(operand_value(a, right) & 0xFF));
        return;
    }

    if (which(reg16, left) >= 0) {
        if (right[0] == '[') {
            char *inside = copy_part(right + 1,
                                     (int)strlen(right) - 2);
            char *plus = strchr(inside, '+');
            if (plus != NULL) {
                char *label = trim(copy_part(inside,
                                             (int)(plus - inside)));
                add_byte(out, 0x8B);
                add_byte(out, 0x87 | (which(reg16, left) << 3));
                put_word(out, spot_of(a, label));
                return;
            }
            if (same(left, "ax")) {
                add_byte(out, 0xA1);
                put_word(out, spot_of(a, trim(inside)));
                return;
            }
            add_byte(out, 0x8B);
            add_byte(out, 0x06 | (which(reg16, left) << 3));
            put_word(out, spot_of(a, trim(inside)));
            return;
        }
        if (strncmp(right, "offset ", 7) == 0 || looks_like_number(right)
            || looks_like_char(right)) {
            add_byte(out, 0xB8 + which(reg16, left));
            put_word(out, operand_value(a, right));
            return;
        }
        if (same(left, "ax")) {
            add_byte(out, 0xA1);
            put_word(out, spot_of(a, right));
            return;
        }
        add_byte(out, 0x8B);
        add_byte(out, 0x06 | (which(reg16, left) << 3));
        put_word(out, spot_of(a, right));
        return;
    }

    if (left[0] == '[') {
        char *inside = copy_part(left + 1, (int)strlen(left) - 2);
        char *plus = strchr(inside, '+');
        char *label = plus != NULL
            ? trim(copy_part(inside, (int)(plus - inside)))
            : trim(inside);
        add_byte(out, 0x89);
        add_byte(out, 0x87 | (which(reg16, right) << 3));
        put_word(out, spot_of(a, label));
        return;
    }

    if (same(right, "ax")) {
        add_byte(out, 0xA3);
        put_word(out, spot_of(a, left));
        return;
    }
    add_byte(out, 0x89);
    add_byte(out, 0x06 | (which(reg16, right) << 3));
    put_word(out, spot_of(a, left));
}

static void do_add_sub_cmp(Asm *a, Bytes *out, const char *head,
                           const char *left, const char *right)
{
    int with_reg = same(head, "add") ? 0x01
        : (same(head, "sub") ? 0x29 : 0x39);
    int with_ax = same(head, "add") ? 0x05
        : (same(head, "sub") ? 0x2D : 0x3D);
    int digit = same(head, "add") ? 0 : (same(head, "sub") ? 5 : 7);

    if (which(reg8, left) >= 0) {
        add_byte(out, 0x80);
        add_byte(out, 0xC0 | (digit << 3) | which(reg8, left));
        add_byte(out, (int)(operand_value(a, right) & 0xFF));
        return;
    }
    if (which(reg16, right) >= 0) {
        add_byte(out, with_reg);
        add_byte(out, 0xC0 | (which(reg16, right) << 3)
                 | which(reg16, left));
        return;
    }
    if (same(left, "ax")) {
        add_byte(out, with_ax);
        put_word(out, operand_value(a, right));
        return;
    }
    a->trouble = join("cannot assemble: ", head);
}

static Bytes *emit(Asm *a, const char *body, long here)
{
    Bytes *out = new_bytes();
    char *head, *rest, *left, *right;

    if (ends_with(body, ":") || ends_with(body, " proc")
        || ends_with(body, " endp") || same(body, "org 100h"))
        return out;

    if (is_data_line(body)) {
        char *kind, *tail;
        head_and_rest(body, &head, &rest);
        head_and_rest(rest, &kind, &tail);
        if (same(kind, "db")) {
            int i, n = text_length(tail);
            for (i = 0; i < n; i++)
                add_byte(out, (unsigned char)tail[i + 1]);
            return out;
        }
        if (strstr(tail, "dup(") != NULL) {
            int count = (int)value_of_number(tail);
            int i;
            for (i = 0; i < count; i++)
                put_word(out, 0);
            return out;
        }
        put_word(out, value_of_number(tail));
        return out;
    }

    head_and_rest(body, &head, &rest);
    two_parts(rest, &left, &right);

    if (same(head, "mov"))
        do_mov(a, out, left, right);
    else if (same(head, "add") || same(head, "sub") || same(head, "cmp"))
        do_add_sub_cmp(a, out, head, left, right);
    else if (same(head, "imul")) {
        add_byte(out, 0xF7);
        add_byte(out, 0xC0 | (5 << 3) | which(reg16, left));
    } else if (same(head, "idiv")) {
        add_byte(out, 0xF7);
        add_byte(out, 0xC0 | (7 << 3) | which(reg16, left));
    } else if (same(head, "div")) {
        add_byte(out, 0xF7);
        add_byte(out, 0xC0 | (6 << 3) | which(reg16, left));
    } else if (same(head, "neg")) {
        add_byte(out, 0xF7);
        add_byte(out, 0xC0 | (3 << 3) | which(reg16, left));
    } else if (same(head, "cwd"))
        add_byte(out, 0x99);
    else if (same(head, "inc"))
        add_byte(out, 0x40 + which(reg16, left));
    else if (same(head, "push"))
        add_byte(out, 0x50 + which(reg16, left));
    else if (same(head, "pop"))
        add_byte(out, 0x58 + which(reg16, left));
    else if (same(head, "ret"))
        add_byte(out, 0xC3);
    else if (same(head, "int")) {
        add_byte(out, 0xCD);
        add_byte(out, (int)value_of_number(rest));
    } else if (same(head, "jmp")) {
        add_byte(out, 0xE9);
        put_word(out, spot_of(a, rest) - (here + 3));
    } else if (jump_index(head) >= 0) {
        /* The 8086 cannot jump far on a condition, so the opposite
           jump steps over a long unconditional one. */
        int k = jump_index(head);
        add_byte(out, jump_codes[jump_index(jump_opposite[k])]);
        add_byte(out, 0x03);
        add_byte(out, 0xE9);
        put_word(out, spot_of(a, rest) - (here + 5));
    } else if (same(head, "call")) {
        add_byte(out, 0xE8);
        put_word(out, spot_of(a, rest) - (here + 3));
    } else if (same(head, "loop")) {
        long gap = spot_of(a, rest) - (here + 2);
        if (gap < -128 || gap > 127)
            a->trouble = join("loop is too far: ", body);
        add_byte(out, 0xE2);
        add_byte(out, (int)(gap & 0xFF));
    } else
        a->trouble = join("cannot assemble: ", body);

    return out;
}

Program *assemble(List *lines)
{
    Asm a;
    Program *p = mem(sizeof(Program));
    List *bodies = new_list();
    List *places = new_list();
    long here = START;
    int i;

    a.names = new_list();
    a.spots = new_list();
    a.trouble = NULL;

    /* first pass: how long is everything, and where does each name sit */
    for (i = 0; i < lines->count; i++) {
        char *body = trim(at(lines, i));
        long *spot;

        if (body[0] == '\0')
            continue;

        spot = mem(sizeof(long));
        *spot = here;

        if (ends_with(body, ":")) {
            add(a.names, copy_part(body, (int)strlen(body) - 1));
            add(a.spots, spot);
        } else if (ends_with(body, " proc")) {
            add(a.names, copy_part(body, (int)strlen(body) - 5));
            add(a.spots, spot);
        } else if (is_data_line(body)) {
            char *head, *rest;
            head_and_rest(body, &head, &rest);
            add(a.names, head);
            add(a.spots, spot);
        }

        add(bodies, body);
        add(places, spot);
        here += size_of(&a, body);
        if (a.trouble != NULL)
            break;
    }

    /* second pass: write the bytes, now that every name has a place */
    p->image = new_bytes();
    p->listing = new_list();
    if (a.trouble == NULL) {
        for (i = 0; i < bodies->count; i++) {
            char *body = at(bodies, i);
            long spot = *(long *)at(places, i);
            Bytes *chunk = emit(&a, body, spot);
            int j;

            if (a.trouble != NULL)
                break;
            if (chunk->count > 0) {
                Piece *piece = mem(sizeof(Piece));
                piece->spot = (int)spot;
                piece->chunk = chunk;
                piece->body = body;
                add(p->listing, piece);
            }
            for (j = 0; j < chunk->count; j++)
                add_byte(p->image, chunk->data[j]);
        }
    }

    p->trouble = a.trouble;
    return p;
}

void write_program(Program *p, const char *path)
{
    FILE *out = fopen(path, "wb");
    if (out == NULL)
        return;
    fwrite(p->image->data, 1, (size_t)p->image->count, out);
    fclose(out);
}

void write_listing(Program *p, const char *path)
{
    FILE *out = fopen(path, "w");
    int i, j, total = 0;

    if (out == NULL)
        return;
    fprintf(out, "ADDRESS , BYTES , INSTRUCTION\n");
    fprintf(out, "-----------------------------------\n");
    for (i = 0; i < p->listing->count; i++) {
        Piece *piece = at(p->listing, i);
        Text *text = new_text();
        for (j = 0; j < piece->chunk->count; j++) {
            char pair[4];
            if (j > 0)
                add_char(text, ' ');
            sprintf(pair, "%02X", piece->chunk->data[j]);
            add_text(text, pair);
        }
        fprintf(out, "%04X , %-18s , %s\n", piece->spot, text->text,
                piece->body);
        total += piece->chunk->count;
    }
    fprintf(out, "-----------------------------------\n");
    fprintf(out, "total bytes = %d\n", total);
    fclose(out);
}
