#include <stdio.h>

#include "report.h"

void problem(List *list, int line, const char *phase, const char *message)
{
    Problem *p = mem(sizeof(Problem));
    p->line = line;
    p->phase = copy_text(phase);
    p->message = copy_text(message);
    add(list, p);
}

void show_problems(List *list, const char *word)
{
    int i, j;

    printf("%ss : %d\n", word, list->count);
    for (i = 0; i < list->count; i++) {
        int best = i;
        for (j = i + 1; j < list->count; j++) {
            Problem *a = at(list, j);
            Problem *b = at(list, best);
            if (a->line < b->line)
                best = j;
        }
        if (best != i) {
            void *keep = at(list, i);
            put(list, i, at(list, best));
            put(list, best, keep);
        }
        {
            Problem *p = at(list, i);
            printf("  line %d : %s %s : %s\n", p->line, p->phase, word,
                   p->message);
        }
    }
}
