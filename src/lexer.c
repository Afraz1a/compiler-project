#include <stdio.h>
#include <string.h>

#include "lexer.h"
#include "report.h"

/* Citu keywords. An identifier is matched first and then looked up
   here, so a name like integer is not read as int and eger. */
static const char *keywords[][2] = {
    {"shuro", "SHURO"},     {"khatam", "KHATAM"},
    {"agar", "AGAR"},       {"wagarna", "WAGARNA"},
    {"jabtak", "JABTAK"},   {"nikal", "NIKAL"},
    {"melado", "MELADO"},   {"dikhao", "DIKHAO"},
    {"aur", "AUR"},         {"ya", "YA"},
    {"nahi", "NAHI"},       {"int16", "INT16"},
    {"int32", "INT32"},     {"uint16", "UINT16"},
    {"uint32", "UINT32"},   {"real", "REAL"},
    {"float", "FLOAT"},     {"char", "CHAR"},
    {NULL, NULL}
};

/* Two character signs come first so that <= is not read as < and =. */
static const char *signs[][2] = {
    {"<=", "LE"}, {">=", "GE"}, {"!=", "NE"},
    {"<", "LT"},  {">", "GT"},  {"=", "EQ"},
    {"+", "PLUS"}, {"-", "MINUS"}, {"*", "STAR"},
    {"/", "SLASH"}, {"%", "PERCENT"},
    {"(", "LPAREN"}, {")", "RPAREN"},
    {"[", "LBRACK"}, {"]", "RBRACK"},
    {";", "SEMI"}, {",", "COMMA"},
    {NULL, NULL}
};

static const char *type_words[] = {
    "INT16", "INT32", "UINT16", "UINT32", "REAL", "FLOAT", "CHAR", NULL
};

static const char *operator_words[] = {
    "LE", "GE", "NE", "LT", "GT", "EQ", "PLUS", "MINUS", "STAR",
    "SLASH", "PERCENT", "AUR", "YA", "NAHI", "MELADO", NULL
};

int is_type_word(const char *kind)
{
    int i;
    for (i = 0; type_words[i] != NULL; i++)
        if (same(kind, type_words[i]))
            return 1;
    return 0;
}

static int is_keyword(const char *kind)
{
    int i;
    for (i = 0; keywords[i][0] != NULL; i++)
        if (same(kind, keywords[i][1]))
            return 1;
    return 0;
}

const char *group_of(const char *kind)
{
    int i;
    if (is_type_word(kind))
        return "TYPE";
    if (is_keyword(kind))
        return "KEYWORD";
    if (same(kind, "IDENTIFIER"))
        return "IDENTIFIER";
    if (same(kind, "NUMBER"))
        return "NUMBER";
    if (same(kind, "REALNUM"))
        return "REAL_NUMBER";
    if (same(kind, "CHARACTER"))
        return "CHARACTER";
    if (same(kind, "STRING"))
        return "STRING";
    if (same(kind, "EOF"))
        return "EOF";
    for (i = 0; operator_words[i] != NULL; i++)
        if (same(kind, operator_words[i]))
            return "OPERATOR";
    return "PUNCTUATOR";
}

static int letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int digit(char c)
{
    return c >= '0' && c <= '9';
}

static Token *make(const char *kind, const char *text, long long value,
                   int line, int col)
{
    Token *t = mem(sizeof(Token));
    t->kind = copy_text(kind);
    t->text = copy_text(text);
    t->value = value;
    t->line = line;
    t->col = col;
    return t;
}

/* Turn the escape sequences inside a character or string into the
   characters they stand for. */
static char *unescape(const char *body, int length)
{
    Text *out = new_text();
    int i;
    for (i = 0; i < length; i++) {
        if (body[i] == '\\' && i + 1 < length) {
            char c = body[i + 1];
            if (c == 'n')
                add_char(out, '\n');
            else if (c == 't')
                add_char(out, '\t');
            else
                add_char(out, c);
            i++;
        } else {
            add_char(out, body[i]);
        }
    }
    return out->text;
}

List *scan(const char *source, List *errors)
{
    List *tokens = new_list();
    int i = 0;
    int line = 1;
    int start_of_line = 0;

    while (source[i] != '\0') {
        int col = i - start_of_line + 1;
        char c = source[i];

        if (c == '\n') {
            line++;
            i++;
            start_of_line = i;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
            continue;
        }

        if (c == '/' && source[i + 1] == '/') {
            while (source[i] != '\0' && source[i] != '\n')
                i++;
            continue;
        }
        if (c == '/' && source[i + 1] == '*') {
            i += 2;
            while (source[i] != '\0' &&
                   !(source[i] == '*' && source[i + 1] == '/')) {
                if (source[i] == '\n') {
                    line++;
                    start_of_line = i + 1;
                }
                i++;
            }
            if (source[i] == '\0')
                problem(errors, line, "lexical",
                        "comment is never closed");
            else
                i += 2;
            continue;
        }

        if (digit(c)) {
            int from = i;
            while (digit(source[i]))
                i++;
            if (source[i] == '.' && digit(source[i + 1])) {
                i++;
                while (digit(source[i]))
                    i++;
                add(tokens, make("REALNUM", copy_part(source + from,
                                                      i - from),
                                 0, line, col));
            } else {
                char *text = copy_part(source + from, i - from);
                add(tokens, make("NUMBER", text, to_number(text),
                                 line, col));
            }
            continue;
        }

        if (letter(c)) {
            int from = i;
            char *word;
            const char *kind = "IDENTIFIER";
            int k;
            while (letter(source[i]) || digit(source[i]))
                i++;
            word = copy_part(source + from, i - from);
            for (k = 0; keywords[k][0] != NULL; k++)
                if (same(word, keywords[k][0])) {
                    kind = keywords[k][1];
                    break;
                }
            add(tokens, make(kind, word, 0, line, col));
            continue;
        }

        if (c == '\'') {
            int from = i;
            char *body;
            i++;
            while (source[i] != '\0' && source[i] != '\'' &&
                   source[i] != '\n') {
                if (source[i] == '\\' && source[i + 1] != '\0')
                    i++;
                i++;
            }
            if (source[i] != '\'') {
                problem(errors, line, "lexical",
                        "character is never closed");
                continue;
            }
            body = unescape(source + from + 1, i - from - 1);
            i++;
            if (strlen(body) != 1) {
                problem(errors, line, "lexical",
                        join("bad character constant ",
                             copy_part(source + from, i - from)));
                continue;
            }
            add(tokens, make("CHARACTER", copy_part(source + from,
                                                    i - from),
                             (unsigned char)body[0], line, col));
            continue;
        }

        if (c == '"') {
            int from = i;
            i++;
            while (source[i] != '\0' && source[i] != '"' &&
                   source[i] != '\n') {
                if (source[i] == '\\' && source[i + 1] != '\0')
                    i++;
                i++;
            }
            if (source[i] != '"') {
                problem(errors, line, "lexical",
                        "text is never closed");
                continue;
            }
            i++;
            {
                Token *t = make("STRING", copy_part(source + from,
                                                    i - from),
                                0, line, col);
                t->word = unescape(source + from + 1, i - from - 2);
                add(tokens, t);
            }
            continue;
        }

        {
            int k;
            int matched = 0;
            for (k = 0; signs[k][0] != NULL; k++) {
                int n = (int)strlen(signs[k][0]);
                if (strncmp(source + i, signs[k][0], (size_t)n) == 0) {
                    add(tokens, make(signs[k][1], signs[k][0], 0,
                                     line, col));
                    i += n;
                    matched = 1;
                    break;
                }
            }
            if (matched)
                continue;
        }

        {
            char bad[2];
            bad[0] = c;
            bad[1] = '\0';
            problem(errors, line, "lexical",
                    join("illegal character ", bad));
            i++;
        }
    }

    add(tokens, make("EOF", "end of file", 0, line,
                     i - start_of_line + 1));
    return tokens;
}

void write_tokens(List *tokens, const char *path)
{
    FILE *out = fopen(path, "w");
    int i;

    if (out == NULL)
        return;
    fprintf(out, "LINE , COL , TOKEN TYPE , LEXEME\n");
    fprintf(out, "-----------------------------------\n");
    for (i = 0; i < tokens->count; i++) {
        Token *t = at(tokens, i);
        fprintf(out, "%d , %d , %s , %s\n", t->line, t->col,
                group_of(t->kind), t->text);
    }
    fprintf(out, "-----------------------------------\n");
    fprintf(out, "total tokens = %d\n", tokens->count);
    fclose(out);
}
