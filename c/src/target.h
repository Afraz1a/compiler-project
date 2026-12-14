#ifndef TARGET_H
#define TARGET_H

#include "util.h"
#include "codegen.h"

typedef struct {
    List *lines;     /* the assembly, one line each */
    List *skipped;   /* quadruples that need the 8087 */
    int removed;     /* loads dropped by the second code generator */
} Assembly;

Assembly *make_target(List *code, int smart);
void write_target(Assembly *a, const char *path);

#endif
