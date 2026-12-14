#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

#define BLOCK 65536

typedef struct Block {
    struct Block *next;
    size_t used;
    char room[BLOCK];
} Block;

static Block *blocks = NULL;

static void *big_piece(size_t bytes)
{
    Block *b = malloc(sizeof(Block) + bytes);
    if (b == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    b->used = 0;
    b->next = blocks;
    blocks = b;
    return b->room;
}

void *mem(size_t bytes)
{
    Block *b;
    void *spot;

    bytes = (bytes + 7) & ~(size_t)7;
    if (bytes > BLOCK)
        return big_piece(bytes);

    if (blocks == NULL || blocks->used + bytes > BLOCK) {
        b = malloc(sizeof(Block));
        if (b == NULL) {
            fprintf(stderr, "out of memory\n");
            exit(1);
        }
        b->used = 0;
        b->next = blocks;
        blocks = b;
    }
    spot = blocks->room + blocks->used;
    blocks->used += bytes;
    memset(spot, 0, bytes);
    return spot;
}

void free_all(void)
{
    while (blocks != NULL) {
        Block *next = blocks->next;
        free(blocks);
        blocks = next;
    }
}

char *copy_text(const char *text)
{
    return copy_part(text, (int)strlen(text));
}

char *copy_part(const char *text, int length)
{
    char *out = mem((size_t)length + 1);
    memcpy(out, text, (size_t)length);
    out[length] = '\0';
    return out;
}

char *join(const char *a, const char *b)
{
    size_t na = strlen(a), nb = strlen(b);
    char *out = mem(na + nb + 1);
    memcpy(out, a, na);
    memcpy(out + na, b, nb);
    out[na + nb] = '\0';
    return out;
}

char *from_number(long long value)
{
    char buffer[32];
    sprintf(buffer, "%lld", value);
    return copy_text(buffer);
}

List *new_list(void)
{
    List *list = mem(sizeof(List));
    list->room = 8;
    list->count = 0;
    list->items = mem(sizeof(void *) * (size_t)list->room);
    return list;
}

void add(List *list, void *item)
{
    if (list->count == list->room) {
        void **bigger = mem(sizeof(void *) * (size_t)list->room * 2);
        memcpy(bigger, list->items, sizeof(void *) * (size_t)list->count);
        list->items = bigger;
        list->room *= 2;
    }
    list->items[list->count++] = item;
}

void *at(List *list, int index)
{
    if (index < 0 || index >= list->count)
        return NULL;
    return list->items[index];
}

void put(List *list, int index, void *item)
{
    if (index >= 0 && index < list->count)
        list->items[index] = item;
}

Text *new_text(void)
{
    Text *t = mem(sizeof(Text));
    t->room = 64;
    t->length = 0;
    t->text = mem((size_t)t->room);
    t->text[0] = '\0';
    return t;
}

static void make_room(Text *t, int extra)
{
    if (t->length + extra + 1 > t->room) {
        int want = t->room;
        char *bigger;
        while (t->length + extra + 1 > want)
            want *= 2;
        bigger = mem((size_t)want);
        memcpy(bigger, t->text, (size_t)t->length + 1);
        t->text = bigger;
        t->room = want;
    }
}

void add_text(Text *t, const char *piece)
{
    int n = (int)strlen(piece);
    make_room(t, n);
    memcpy(t->text + t->length, piece, (size_t)n + 1);
    t->length += n;
}

void add_char(Text *t, char c)
{
    make_room(t, 1);
    t->text[t->length++] = c;
    t->text[t->length] = '\0';
}

Bytes *new_bytes(void)
{
    Bytes *b = mem(sizeof(Bytes));
    b->room = 256;
    b->count = 0;
    b->data = mem((size_t)b->room);
    return b;
}

void add_byte(Bytes *b, int value)
{
    if (b->count == b->room) {
        unsigned char *bigger = mem((size_t)b->room * 2);
        memcpy(bigger, b->data, (size_t)b->count);
        b->data = bigger;
        b->room *= 2;
    }
    b->data[b->count++] = (unsigned char)(value & 0xFF);
}

int same(const char *a, const char *b)
{
    return strcmp(a, b) == 0;
}

int is_whole_number(const char *text)
{
    int i = 0;
    if (text[0] == '-')
        i = 1;
    if (text[i] == '\0')
        return 0;
    for (; text[i] != '\0'; i++)
        if (text[i] < '0' || text[i] > '9')
            return 0;
    return 1;
}

long long to_number(const char *text)
{
    return strtoll(text, NULL, 10);
}
