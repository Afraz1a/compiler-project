#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"
#include "report.h"

typedef struct {
    List *tokens;
    int pos;
    List *errors;
    jmp_buf recover;
} Parser;

static Node *expression(Parser *p);
static Node *block(Parser *p);
static Node *statement(Parser *p);

/* Every type keyword becomes one of the six real type names. float is
   another way of writing real. */
const char *type_name_of(const char *kind)
{
    if (same(kind, "INT16"))
        return "int16";
    if (same(kind, "INT32"))
        return "int32";
    if (same(kind, "UINT16"))
        return "uint16";
    if (same(kind, "UINT32"))
        return "uint32";
    if (same(kind, "REAL") || same(kind, "FLOAT"))
        return "real";
    if (same(kind, "CHAR"))
        return "char";
    return NULL;
}

static const char *relop_of(const char *kind)
{
    if (same(kind, "EQ")) return "=";
    if (same(kind, "NE")) return "!=";
    if (same(kind, "LT")) return "<";
    if (same(kind, "LE")) return "<=";
    if (same(kind, "GT")) return ">";
    if (same(kind, "GE")) return ">=";
    return NULL;
}

static const char *addop_of(const char *kind)
{
    if (same(kind, "PLUS")) return "+";
    if (same(kind, "MINUS")) return "-";
    return NULL;
}

static const char *mulop_of(const char *kind)
{
    if (same(kind, "STAR")) return "*";
    if (same(kind, "SLASH")) return "/";
    if (same(kind, "PERCENT")) return "%";
    return NULL;
}

static Node *new_node(const char *kind, int line)
{
    Node *n = mem(sizeof(Node));
    n->kind = copy_text(kind);
    n->line = line;
    return n;
}

static Token *look(Parser *p)
{
    return at(p->tokens, p->pos);
}

static const char *kind(Parser *p)
{
    return ((Token *)at(p->tokens, p->pos))->kind;
}

static void step(Parser *p)
{
    if (!same(kind(p), "EOF"))
        p->pos++;
}

static void fail(Parser *p, const char *message)
{
    Token *t = look(p);
    problem(p->errors, t->line, "syntax", message);
    longjmp(p->recover, 1);
}

static Token *take(Parser *p, const char *want)
{
    Token *t = look(p);
    if (!same(t->kind, want))
        fail(p, join(join("expected ", want),
                     join(" but found ", t->text)));
    step(p);
    return t;
}

static int starts_statement(const char *k)
{
    return is_type_word(k) || same(k, "IDENTIFIER") || same(k, "AGAR")
        || same(k, "JABTAK") || same(k, "NIKAL") || same(k, "DIKHAO");
}

static void resync(Parser *p)
{
    while (!same(kind(p), "EOF") && !same(kind(p), "KHATAM")) {
        if (same(kind(p), "SEMI")) {
            step(p);
            return;
        }
        if (starts_statement(kind(p)))
            return;
        step(p);
    }
}

static List *statements(Parser *p, const char *stop)
{
    List *body = new_list();
    while (!same(kind(p), "EOF") && !same(kind(p), stop)) {
        int here = p->pos;
        if (setjmp(p->recover) == 0) {
            Node *one = statement(p);
            if (one != NULL)
                add(body, one);
        } else {
            resync(p);
        }
        if (p->pos == here)
            step(p);
    }
    return body;
}

static Node *declaration(Parser *p)
{
    Token *t = look(p);
    const char *datatype = type_name_of(t->kind);
    Token *name;
    Node *n;

    step(p);
    name = take(p, "IDENTIFIER");

    if (same(kind(p), "LBRACK")) {
        Token *size;
        step(p);
        size = take(p, "NUMBER");
        take(p, "RBRACK");
        take(p, "SEMI");
        n = new_node("Array", t->line);
        n->datatype = copy_text(datatype);
        n->name = name->text;
        n->number = size->value;
        return n;
    }

    n = new_node("Declare", t->line);
    n->datatype = copy_text(datatype);
    n->name = name->text;
    if (same(kind(p), "MELADO")) {
        step(p);
        n->value = expression(p);
    }
    take(p, "SEMI");
    return n;
}

static Node *assignment(Parser *p)
{
    Token *name = take(p, "IDENTIFIER");
    Node *n;

    if (same(kind(p), "LBRACK")) {
        step(p);
        n = new_node("SetItem", name->line);
        n->name = name->text;
        n->index = expression(p);
        take(p, "RBRACK");
        take(p, "MELADO");
        n->value = expression(p);
        take(p, "SEMI");
        return n;
    }

    take(p, "MELADO");
    n = new_node("Set", name->line);
    n->name = name->text;
    n->value = expression(p);
    take(p, "SEMI");
    return n;
}

static Node *if_statement(Parser *p)
{
    Token *t = take(p, "AGAR");
    Node *n = new_node("If", t->line);
    take(p, "LPAREN");
    n->test = expression(p);
    take(p, "RPAREN");
    n->yes = block(p);
    if (same(kind(p), "WAGARNA")) {
        step(p);
        n->no = block(p);
    }
    return n;
}

static Node *while_statement(Parser *p)
{
    Token *t = take(p, "JABTAK");
    Node *n = new_node("While", t->line);
    take(p, "LPAREN");
    n->test = expression(p);
    take(p, "RPAREN");
    n->yes = block(p);
    return n;
}

static Node *break_statement(Parser *p)
{
    Token *t = take(p, "NIKAL");
    take(p, "SEMI");
    return new_node("Break", t->line);
}

static Node *argument(Parser *p)
{
    if (same(kind(p), "STRING")) {
        Token *t = take(p, "STRING");
        Node *n = new_node("Text", t->line);
        n->text = t->word;
        return n;
    }
    return expression(p);
}

static Node *print_statement(Parser *p)
{
    Token *t = take(p, "DIKHAO");
    Node *n = new_node("Print", t->line);
    n->body = new_list();
    take(p, "LPAREN");
    add(n->body, argument(p));
    while (same(kind(p), "COMMA")) {
        step(p);
        add(n->body, argument(p));
    }
    take(p, "RPAREN");
    take(p, "SEMI");
    return n;
}

static Node *block(Parser *p)
{
    Token *t = take(p, "SHURO");
    Node *n = new_node("Block", t->line);
    n->body = statements(p, "KHATAM");
    take(p, "KHATAM");
    return n;
}

static Node *statement(Parser *p)
{
    const char *k = kind(p);
    if (is_type_word(k))
        return declaration(p);
    if (same(k, "IDENTIFIER"))
        return assignment(p);
    if (same(k, "AGAR"))
        return if_statement(p);
    if (same(k, "JABTAK"))
        return while_statement(p);
    if (same(k, "NIKAL"))
        return break_statement(p);
    if (same(k, "DIKHAO"))
        return print_statement(p);
    fail(p, join("expected a statement but found ", look(p)->text));
    return NULL;
}

/* Expressions, lowest level of precedence first. Each level is a loop
   so that the operators come out left associative. */
static Node *primary(Parser *p)
{
    Token *t = look(p);
    Node *n;

    if (same(t->kind, "IDENTIFIER")) {
        step(p);
        if (same(kind(p), "LBRACK")) {
            step(p);
            n = new_node("Item", t->line);
            n->name = t->text;
            n->index = expression(p);
            take(p, "RBRACK");
            return n;
        }
        n = new_node("Name", t->line);
        n->name = t->text;
        return n;
    }
    if (same(t->kind, "NUMBER")) {
        step(p);
        n = new_node("Number", t->line);
        n->number = t->value;
        return n;
    }
    if (same(t->kind, "REALNUM")) {
        step(p);
        n = new_node("RealNumber", t->line);
        n->text = t->text;
        return n;
    }
    if (same(t->kind, "CHARACTER")) {
        step(p);
        n = new_node("Character", t->line);
        n->number = t->value;
        return n;
    }
    if (same(t->kind, "LPAREN")) {
        step(p);
        n = expression(p);
        take(p, "RPAREN");
        return n;
    }
    fail(p, join("expected an expression but found ", t->text));
    return NULL;
}

static Node *unary(Parser *p)
{
    Token *t = look(p);
    Node *n;
    if (same(t->kind, "MINUS")) {
        step(p);
        n = new_node("Negate", t->line);
        n->value = unary(p);
        return n;
    }
    if (same(t->kind, "NAHI")) {
        step(p);
        n = new_node("Not", t->line);
        n->value = unary(p);
        return n;
    }
    return primary(p);
}

static Node *binary(const char *op, int line, Node *left, Node *right)
{
    Node *n = new_node("Binary", line);
    n->op = copy_text(op);
    n->left = left;
    n->right = right;
    return n;
}

static Node *term(Parser *p)
{
    Node *left = unary(p);
    while (mulop_of(kind(p)) != NULL) {
        Token *t = look(p);
        const char *op = mulop_of(t->kind);
        step(p);
        left = binary(op, t->line, left, unary(p));
    }
    return left;
}

static Node *sum_part(Parser *p)
{
    Node *left = term(p);
    while (addop_of(kind(p)) != NULL) {
        Token *t = look(p);
        const char *op = addop_of(t->kind);
        step(p);
        left = binary(op, t->line, left, term(p));
    }
    return left;
}

static Node *compare(Parser *p)
{
    Node *left = sum_part(p);
    if (relop_of(kind(p)) != NULL) {
        Token *t = look(p);
        const char *op = relop_of(t->kind);
        step(p);
        return binary(op, t->line, left, sum_part(p));
    }
    return left;
}

static Node *and_part(Parser *p)
{
    Node *left = compare(p);
    while (same(kind(p), "AUR")) {
        Token *t = look(p);
        step(p);
        left = binary("aur", t->line, left, compare(p));
    }
    return left;
}

static Node *expression(Parser *p)
{
    Node *left = and_part(p);
    while (same(kind(p), "YA")) {
        Token *t = look(p);
        step(p);
        left = binary("ya", t->line, left, and_part(p));
    }
    return left;
}

Node *parse(List *tokens, List *errors)
{
    Parser p;
    Node *program;

    p.tokens = tokens;
    p.pos = 0;
    p.errors = errors;

    program = new_node("Program", 1);
    program->body = statements(&p, "EOF");
    return program;
}

/* Writing the tree out. The label carries the plain values of the node
   and then its type, and the children follow indented one more step,
   in the order they were written in the program. */
static void show(Node *n, int depth, List *lines)
{
    Text *label = new_text();
    int i;

    add_text(label, n->kind);

    if (same(n->kind, "Declare") || same(n->kind, "Array")) {
        add_text(label, " ");
        add_text(label, n->datatype);
        add_text(label, " ");
        add_text(label, n->name);
        if (same(n->kind, "Array")) {
            add_text(label, " ");
            add_text(label, from_number(n->number));
        }
    } else if (same(n->kind, "Set") || same(n->kind, "SetItem")
               || same(n->kind, "Name") || same(n->kind, "Item")) {
        add_text(label, " ");
        add_text(label, n->name);
    } else if (same(n->kind, "Binary")) {
        add_text(label, " ");
        add_text(label, n->op);
    } else if (same(n->kind, "Number")) {
        add_text(label, " ");
        add_text(label, from_number(n->number));
    } else if (same(n->kind, "Character")) {
        add_text(label, " ");
        add_char(label, (char)n->number);
    } else if (same(n->kind, "Text") || same(n->kind, "RealNumber")) {
        add_text(label, " ");
        add_text(label, n->text);
    }

    if (n->type != NULL) {
        add_text(label, " : ");
        add_text(label, n->type);
    }

    {
        Text *line = new_text();
        for (i = 0; i < depth; i++)
            add_text(line, "    ");
        add_text(line, label->text);
        add(lines, line->text);
    }

    /* children, in the order the program writes them */
    if (same(n->kind, "Declare")) {
        if (n->value != NULL)
            show(n->value, depth + 1, lines);
    } else if (same(n->kind, "Set")) {
        show(n->value, depth + 1, lines);
    } else if (same(n->kind, "SetItem")) {
        show(n->index, depth + 1, lines);
        show(n->value, depth + 1, lines);
    } else if (same(n->kind, "Item")) {
        show(n->index, depth + 1, lines);
    } else if (same(n->kind, "Negate") || same(n->kind, "Not")) {
        show(n->value, depth + 1, lines);
    } else if (same(n->kind, "Binary")) {
        show(n->left, depth + 1, lines);
        show(n->right, depth + 1, lines);
    } else if (same(n->kind, "If")) {
        show(n->test, depth + 1, lines);
        show(n->yes, depth + 1, lines);
        if (n->no != NULL)
            show(n->no, depth + 1, lines);
    } else if (same(n->kind, "While")) {
        show(n->test, depth + 1, lines);
        show(n->yes, depth + 1, lines);
    } else if (n->body != NULL) {
        for (i = 0; i < n->body->count; i++)
            show(at(n->body, i), depth + 1, lines);
    }
}

void write_tree(Node *tree, const char *path)
{
    List *lines = new_list();
    FILE *out = fopen(path, "w");
    int i;

    if (out == NULL)
        return;
    show(tree, 0, lines);
    fprintf(out, "PARSE TREE\n");
    fprintf(out, "-----------------------------------\n");
    for (i = 0; i < lines->count; i++)
        fprintf(out, "%s\n", (char *)at(lines, i));
    fprintf(out, "-----------------------------------\n");
    fprintf(out, "total nodes = %d\n", lines->count);
    fclose(out);
}
