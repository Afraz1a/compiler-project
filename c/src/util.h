#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>

/* All memory comes from one arena and is freed in one go when the
   compiler finishes, so nothing in the rest of the code has to think
   about freeing anything. */
void *mem(size_t bytes);
char *copy_text(const char *text);
char *copy_part(const char *text, int length);
char *join(const char *a, const char *b);
char *from_number(long long value);
void free_all(void);

/* A list that grows. It holds pointers, so every kind of list in the
   compiler is the same list. */
typedef struct {
    void **items;
    int count;
    int room;
} List;

List *new_list(void);
void add(List *list, void *item);
void *at(List *list, int index);
void put(List *list, int index, void *item);

/* A line of text being built up a piece at a time. */
typedef struct {
    char *text;
    int length;
    int room;
} Text;

Text *new_text(void);
void add_text(Text *t, const char *piece);
void add_char(Text *t, char c);

/* Bytes of the program being assembled. */
typedef struct {
    unsigned char *data;
    int count;
    int room;
} Bytes;

Bytes *new_bytes(void);
void add_byte(Bytes *b, int value);

int same(const char *a, const char *b);
int is_whole_number(const char *text);
long long to_number(const char *text);

#endif
