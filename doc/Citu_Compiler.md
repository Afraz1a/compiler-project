# Citu Language and Compiler

Student ID: BSCS23029

Repository: https://github.com/Afraz1a/compiler-project

Citu is a small language whose keywords are Urdu words. The compiler is
written in C and lives in the `c` folder. Build it and run it like
this:

```
cd c
```

```
mingw32-make
```

```
cituc ../examples/search.citu
```

The same compiler was first written in Python and is kept in the
`python` folder. The two were written from the same design and produce
byte for byte the same files, so either can be used to check the other.

It has seven parts, and each part writes its result into the build
folder.

| File | Part | Writes |
|---|---|---|
| `c/src/lexer.c` | lexical analysis | `name.tokens` |
| `c/src/parser.c` | syntax analysis | `name.tree` |
| `c/src/semantic.c` | semantic analysis | `name.symbols` |
| `c/src/codegen.c` | intermediate code | `name.tac` |
| `c/src/optimizer.c` | optimisation | `name.opt.tac`, `name.report` |
| `c/src/target.c` | target code | `name.asm`, `name.opt.asm` |
| `c/src/assembler.c` | machine code | `name.com`, `name.lst` |

The keywords are:

| Keyword | Meaning | Keyword | Meaning |
|---|---|---|---|
| `shuro` | `{` | `melado` | assignment |
| `khatam` | `}` | `dikhao` | print |
| `agar` | if | `aur` | and |
| `wagarna` | else | `ya` | or |
| `jabtak` | while | `nahi` | not |
| `nikal` | break | | |

Assignment is the word `melado`, so `=` is used for the equality test.

The types are `char`, `int16`, `uint16`, `int32`, `uint32` and `real`.
`float` means the same as `real`. Arrays of one dimension are allowed.

---

## 1. Example Programs

### 1.1 search.citu

Finds the first zero in an array. Uses an array, a `jabtak` loop,
`agar` and `wagarna`, and `nikal` to leave the loop early.

```
int32 size melado 8;
int32 a[8];

a[0] melado 14;
a[1] melado 7;
a[2] melado 23;
a[3] melado 0;
a[4] melado 9;
a[5] melado 0;
a[6] melado 31;
a[7] melado 5;

int32 i melado 0;
int32 found melado -1;

jabtak ( i < size ) shuro
    agar ( a[i] = 0 ) shuro
        found melado i;
        nikal;
    khatam
    i melado i + 1;
khatam

agar ( found < 0 ) shuro
    dikhao("no zero in the array");
khatam wagarna shuro
    dikhao("first zero at index ", found);
khatam
```

The first zero is at index 3.

### 1.2 primes.citu

Prints the prime numbers below 40. Uses nested `jabtak` loops, the `%`
operator, `nikal` in the inner loop, `aur` and `nahi`, and the unsigned
types. `d` and `prime` are declared inside the loop body, so they belong
to that block.

```
uint16 limit melado 40;
uint16 n melado 2;
uint16 count melado 0;
uint32 total melado 0;

jabtak ( n < limit ) shuro
    uint16 d melado 2;
    int16 prime melado 1;

    jabtak ( d * d <= n ) shuro
        agar ( n % d = 0 ) shuro
            prime melado 0;
            nikal;
        khatam
        d melado d + 1;
    khatam

    agar ( prime = 1 aur nahi (n = 1) ) shuro
        dikhao(n, " is prime");
        count melado count + 1;
        total melado total + n;
    khatam

    n melado n + 1;
khatam

dikhao("primes below ", limit, " = ", count);
dikhao("their sum = ", total);
```

There are 12 primes below 40 and their sum is 197.

### 1.3 average.citu

Finds the lowest, highest and mean of ten marks and gives a grade. Uses
an array of `int16`, `int32` working totals, a character constant, `ya`,
and `agar` with `wagarna` used as a chain.

```
int32 count melado 10;
int16 marks[10];

marks[0] melado 72;
marks[1] melado 48;
marks[2] melado 91;
marks[3] melado 65;
marks[4] melado 33;
marks[5] melado 88;
marks[6] melado 57;
marks[7] melado 79;
marks[8] melado 95;
marks[9] melado 61;

int16 lowest melado 32767;
int16 highest melado -32768;
int32 sum melado 0;
int32 passed melado 0;
int32 k melado 0;

jabtak ( k < count ) shuro
    agar ( marks[k] < lowest ) shuro
        lowest melado marks[k];
    khatam
    agar ( marks[k] > highest ) shuro
        highest melado marks[k];
    khatam
    sum melado sum + marks[k];
    agar ( marks[k] >= 50 ) shuro
        passed melado passed + 1;
    khatam
    k melado k + 1;
khatam

int32 mean melado sum / count;
char grade melado 'F';

agar ( mean >= 80 ) shuro
    grade melado 'A';
khatam wagarna shuro
    agar ( mean >= 70 ) shuro
        grade melado 'B';
    khatam wagarna shuro
        agar ( mean >= 60 ya mean >= 55 ) shuro
            grade melado 'C';
        khatam
    khatam
khatam

dikhao("lowest = ", lowest);
dikhao("highest = ", highest);
dikhao("sum = ", sum);
dikhao("mean = ", mean);
dikhao("passed = ", passed, " of ", count);
dikhao("grade = ", grade);
```

The lowest is 33, the highest is 95, the sum is 689, the mean is 68,
8 of 10 passed and the grade is C.

---

## 2. Citu Grammar

### 2.1 Lexical rules

C has no regular expressions, so the scanner reads the source one
character at a time and decides from the first character what is
coming. The patterns below say what each kind of token looks like, and
the scanner follows them in this order.

| Token | Regular expression |
|---|---|
| newline | `\n` |
| space | `[ \t\r]+` |
| comment | `//[^\n]*` or `/\*[\s\S]*?\*/` |
| real | `\d+\.\d*` or `\.\d+` |
| number | `\d+` |
| character | `'(?:\\.\|[^'\\\n])'` |
| string | `"(?:\\.\|[^"\\\n])*"` |
| identifier | `[A-Za-z_][A-Za-z0-9_]*` |
| symbol | `<=\|>=\|!=\|[-+*/%<>=()\[\];,]` |
| unknown | `.` |

The order matters. Comment comes before symbol, otherwise `/*` is read
as `/` and `*`. Real comes before number, otherwise `3.14` is read as
`3`, `.` and `14`. Character and string come before identifier.
`<=`, `>=` and `!=` come before `<`, `>` and `=`. The rule `unknown`
is last, so an illegal character is reported and the scanner still moves
forward.

Keywords have no rule of their own. They match the identifier rule and
are then looked up in a table, so `integer` is not read as `int` and
`eger`.

The token names are:

```
SHURO KHATAM AGAR WAGARNA JABTAK NIKAL MELADO DIKHAO AUR YA NAHI
INT16 INT32 UINT16 UINT32 REAL FLOAT CHAR
IDENTIFIER NUMBER REALNUM CHARACTER STRING
LE GE NE LT GT EQ PLUS MINUS STAR SLASH PERCENT
LPAREN RPAREN LBRACK RBRACK SEMI COMMA
EOF
```

That is 40 terminals.

### 2.2 Syntax rules

There are 69 productions and 31 nonterminals. The start symbol is
`program` and `λ` is the empty string. There is no left recursion, and
no two choices of the same nonterminal start with the same token.

```
 1  program     → statements
 2  statements  → statement statements
 3  statements  → λ
 4  statement   → declaration
 5  statement   → assignment
 6  statement   → ifpart
 7  statement   → whilepart
 8  statement   → breakpart
 9  statement   → printpart

10  declaration → type id decltail
11  decltail    → [ num ] ;
12  decltail    → melado expression ;
13  decltail    → ;
14  type        → int16
15  type        → int32
16  type        → uint16
17  type        → uint32
18  type        → real
19  type        → float
20  type        → char

21  assignment  → id asgtail
22  asgtail     → [ expression ] melado expression ;
23  asgtail     → melado expression ;

24  ifpart      → agar ( expression ) block elsepart
25  elsepart    → wagarna block
26  elsepart    → λ
27  whilepart   → jabtak ( expression ) block
28  breakpart   → nikal ;

29  printpart   → dikhao ( arglist ) ;
30  arglist     → arg argtail
31  argtail     → , arg argtail
32  argtail     → λ
33  arg         → string
34  arg         → expression

35  block       → shuro statements khatam

36  expression  → andpart ortail
37  ortail      → ya andpart ortail
38  ortail      → λ
39  andpart     → compare andtail
40  andtail     → aur compare andtail
41  andtail     → λ
42  compare     → sum comptail
43  comptail    → relop sum
44  comptail    → λ
45  relop       → =
46  relop       → !=
47  relop       → <
48  relop       → <=
49  relop       → >
50  relop       → >=
51  sum         → term sumtail
52  sumtail     → + term sumtail
53  sumtail     → - term sumtail
54  sumtail     → λ
55  term        → unary termtail
56  termtail    → * unary termtail
57  termtail    → / unary termtail
58  termtail    → % unary termtail
59  termtail    → λ
60  unary       → - unary
61  unary       → nahi unary
62  unary       → primary
63  primary     → id primtail
64  primary     → num
65  primary     → realnum
66  primary     → charconst
67  primary     → ( expression )
68  primtail    → [ expression ]
69  primtail    → λ
```

One token is enough to choose a statement: a type keyword begins a
declaration, `id` begins an assignment, and `agar`, `jabtak`, `nikal`
and `dikhao` begin one each. A declaration and an assignment both carry
on with `id`, so the common part is left factored into `decltail` and
`asgtail`.

Precedence is one nonterminal per level, lowest first:
`ya`, then `aur`, then the relational operators, then `+ -`, then
`* / %`, then unary, then primary. Each level uses the `...tail` form so
there is no left recursion, and the parser writes each tail as a loop so
`+ - * / %` stay left-associative.

`comptail` does not call itself, so relational operators cannot chain
and `a < b < c` is a syntax error. The body of `agar` and `jabtak` is
always a `block`, so there is no dangling else problem.

### 2.3 FIRST and FOLLOW

`S` is the set of tokens that can start a statement, that is
`int16 int32 uint16 uint32 real float char id agar jabtak nikal dikhao`.

| Nonterminal | FIRST | FOLLOW |
|---|---|---|
| program | S λ | $ |
| statements | S λ | $ khatam |
| statement | S | S khatam $ |
| declaration | type keywords | S khatam $ |
| decltail | [ melado ; | S khatam $ |
| type | the 7 type keywords | id |
| assignment | id | S khatam $ |
| asgtail | [ melado | S khatam $ |
| ifpart | agar | S khatam $ |
| elsepart | wagarna λ | S khatam $ |
| whilepart | jabtak | S khatam $ |
| breakpart | nikal | S khatam $ |
| printpart | dikhao | S khatam $ |
| block | shuro | S khatam wagarna $ |
| arglist | string id num realnum char ( - nahi | ) |
| argtail | , λ | ) |
| arg | string id num realnum char ( - nahi | ) , |
| expression | id num realnum char ( - nahi | ) , ; ] |
| ortail | ya λ | ) , ; ] |
| andpart | id num realnum char ( - nahi | ) , ; ] ya |
| andtail | aur λ | ) , ; ] ya |
| compare | id num realnum char ( - nahi | ) , ; ] aur ya |
| comptail | = != < <= > >= λ | ) , ; ] aur ya |
| relop | = != < <= > >= | id num realnum char ( - nahi |
| sum | id num realnum char ( - nahi | relops ) , ; ] aur ya |
| sumtail | + - λ | relops ) , ; ] aur ya |
| term | id num realnum char ( - nahi | + - relops ) , ; ] aur ya |
| termtail | * / % λ | + - relops ) , ; ] aur ya |
| unary | id num realnum char ( - nahi | * / % + - relops ) , ; ] aur ya |
| primary | id num realnum char ( | * / % + - relops ) , ; ] aur ya |
| primtail | [ λ | * / % + - relops ) , ; ] aur ya |

### 2.4 The parsing table

For `A → α` the table gets `M[A,a] = A → α` for every `a` in FIRST(α),
and if `λ` is in FIRST(α) then also for every `a` in FOLLOW(A). A blank
cell is an error.

Doing this for all 69 productions fills 222 cells and no cell gets two
productions, so the grammar is LL(1). The parser is written as recursive
descent with one function per nonterminal, which makes the same choice
the table would make, with one token of lookahead and no backtracking.

---

## 3. Data Structures

| Structure | Where | Shape |
|---|---|---|
| arena | `util.c` | a chain of large blocks |
| growing list | `util.c` | array of pointers that doubles |
| text builder | `util.c` | character array that doubles |
| byte buffer | `util.c` | byte array that doubles |
| token | `lexer.c` | struct of six fields |
| token list | `lexer.c` | list of `Token` |
| keyword table | `lexer.c` | array of word and name pairs |
| tree node | `parser.c` | one struct holding every field |
| scope stack | `semantic.c` | list of lists of `Symbol` |
| symbol table | `semantic.c` | list of `Symbol` |
| quadruple | `codegen.c` | struct of four strings |
| known values | `optimizer.c` | two lists side by side |
| register tracker | `target.c` | two strings, one per register |
| name table | `assembler.c` | list of names, list of addresses |
| program image | `assembler.c` | byte buffer |
| error list | `report.c` | list of `Problem` |

**Token.** One object per token, holding the token name, the exact text,
the value behind a literal, and the line and column. The line and column
are kept so that the later parts can still report an error on the right
line once the source text itself is gone.

**Token list.** A plain list of tokens ending with `EOF`. It is a list
rather than a stream, so the parser is only an index into it.

**Keyword table.** An array of pairs, the word and its token name. Every
identifier is looked up in it and becomes a keyword if it is found.

**Tree node.** One object per node, holding its kind, its line, its type,
the symbol it refers to, and its children under their own names such as
`test`, `yes`, `no`, `left` and `right`. There are 19 kinds: Program,
Declare, Array, Set, SetItem, If, While, Break, Print, Block, Binary,
Negate, Not, Name, Item, Number, RealNumber, Character and Text.

The tree is abstract, so brackets, semicolons and the chain productions
are not in it. `i + 1` is one Binary node with two children. The whole of
search.citu is 62 nodes.

The type and the symbol start empty and are filled in by the semantic
part, so the code generator does not have to look anything up.

**Scope stack.** A list of lists. Entering a `shuro ... khatam` block
pushes an empty list and leaving it pops one. A lookup walks the stack
from the back, so an inner declaration hides an outer one of the same
name. A declaration only looks in the last list, so declaring the same
name twice in one block is an error but shadowing is allowed.

**Symbol table.** A list of every symbol that was ever declared. Popping
a scope hides it from lookup but does not remove it from this list, which
is what gets written to the symbol file and what the code generator walks
to reserve storage. Each symbol holds its name, the name used in the
generated code, whether it is a plain variable or an array, its type, its
number of elements, its byte offset, its scope, its line, and whether it
has been given a value yet.

The second name is needed because two different blocks can both declare a
`d`. They are different variables and must not share storage, so the
second one is called `d_2`.

**Quadruple list.** The three address code, a flat list where each entry
is four strings: the operation, two arguments and a result. It is kept
flat because the position in the list is the jump target. A missing
argument is written `-`. Temporaries are `t0`, `t1` and so on, and labels
are `L0`, `L1` and so on. The operations are:

```
alloc copy
add sub mul div mod neg
eq ne lt le gt ge
not
load store
label goto iffalse iftrue
write line
stop
```

The generator also keeps a list of the exit labels of the loops it is
inside. `jabtak` pushes its exit label before the body and pops it after,
so `nikal` is a `goto` to the last one. It is also how the compiler knows
that a `nikal` outside any loop has nowhere to jump.

**Error list.** One list of line, part and message, filled by all
the parts, so one run reports every problem instead of only the first.
The semantic part keeps a second list of the same shape for warnings.
A warning says the program is suspicious but still legal, such as reading
a variable before it is given a value, so it is printed but does not stop
code generation.

---

## 4. Intermediate File Format

Every part writes one file into the build folder. The first four are
plain text with the same shape: a heading line with the column names, a line of
dashes, the rows, another line of dashes, and a total. The fields are
separated by a space, a comma and a space.

| Part | File | Holds |
|---|---|---|
| lexical analysis | `name.tokens` | one line per token |
| syntax analysis | `name.tree` | the tree, indented |
| semantic analysis | `name.symbols` | one line per symbol |
| intermediate code | `name.tac` | one line per quadruple |
| optimisation | `name.opt.tac` | the quadruples after optimising |
| optimisation | `name.report` | what the optimiser changed |
| target code | `name.asm` | assembly, one group per quadruple |
| target code | `name.opt.asm` | assembly after register reuse |
| machine code | `name.lst` | address, bytes and instruction |
| machine code | `name.com` | the program, ready to run |

### 4.1 name.tokens

```
LINE , COL , TOKEN TYPE , LEXEME
-----------------------------------
1 , 1 , TYPE , int32
1 , 7 , IDENTIFIER , size
1 , 12 , KEYWORD , melado
1 , 19 , NUMBER , 8
1 , 20 , PUNCTUATOR , ;
-----------------------------------
total tokens = 133
```

The token type is the category, which is one of TYPE, KEYWORD,
IDENTIFIER, NUMBER, REAL_NUMBER, CHARACTER, STRING, OPERATOR,
PUNCTUATOR and EOF. The last token is always EOF.

### 4.2 name.tree

```
PARSE TREE
-----------------------------------
Program
    Declare int32 size
        Number 8 : number
    Array int32 a 8
    SetItem a
        Number 0 : number
        Number 14 : number
-----------------------------------
total nodes = 62
```

One node per line with four spaces for each level. A node shows its kind,
then the plain values it carries, then a colon and its type once the
semantic part has filled it in. The indentation is the only structure:
anything printed deeper than a node is a child of it.

### 4.3 name.symbols

```
NAME , KIND , TYPE , LENGTH , WIDTH , OFFSET , SCOPE , LINE
-------------------------------------------------------------
size , scalar , int32 , 1 , 4 , 0 , 0 , 1
a , array , int32 , 8 , 32 , 4 , 0 , 2
i , scalar , int32 , 1 , 4 , 36 , 0 , 13
found , scalar , int32 , 1 , 4 , 40 , 0 , 14
-------------------------------------------------------------
total symbols = 4
total bytes = 44
```

In declaration order, so the offsets go upwards down the page. The scope
is 0 for the program itself and 1, 2 and so on inside blocks. The width
is the width of one element times the length.

### 4.4 name.tac

```
INDEX , OP , ARG1 , ARG2 , RESULT
-----------------------------------
0 , alloc , int32 , 1 , size
1 , alloc , int32 , 8 , a
4 , copy , 8 , - , size
5 , store , 0 , 14 , a
13 , copy , 0 , - , i
14 , neg , 1 , - , t0
15 , copy , t0 , - , found
16 , label , L0 , - , -
17 , lt , i , size , t1
18 , iffalse , t1 , L1 , -
19 , load , a , i , t2
20 , eq , t2 , 0 , t3
21 , iffalse , t3 , L2 , -
-----------------------------------
total instructions = 40
```

The index is the jump target, so `goto L1` goes to the line that holds
`label , L1`. The `alloc` lines come first, one for each symbol, so the
file is complete on its own.

Reading lines 16 to 21: `L0` is the top of the loop, `t1` is `i < size`,
if that is false jump out of the loop to `L1`, otherwise load `a[i]` into
`t2`, compare it with 0 into `t3`, and if that is false skip the body of
the `agar` to `L2`.

If any part reports an error, no `.tac` file is written.

### 4.5 name.opt.tac and name.report

The quadruples again after the optimiser, in exactly the format of
section 4.4, and a short report of what it changed.

```
WHAT WAS DONE , HOW MANY
-----------------------------------
copies joined up , 5
copies propagated , 2
dead instructions , 1
folded constants , 1
jumps removed , 0
labels removed , 0
simplified , 0
unreachable instructions , 0
-----------------------------------
instructions before = 100
instructions after = 94
```

The optimiser works in two halves. The first works inside one basic
block, which is a run of quadruples with no label in the middle and no
jump out of it, so the order they run in is known. There it folds
constants (`3 * 4` becomes `12`), simplifies by the rules of arithmetic
(`x + 0` becomes `x`, `x * 0` becomes `0`), and propagates copies, so a
name that was just given a value is replaced by that value further down
the block.

The second half works over the whole list. It joins up copies, so
`add i 1 t4` followed by `copy t4 - i` becomes `add i 1 i` whenever the
temporary is read nowhere else; it deletes instructions whose result is
never read; it deletes instructions that cannot be reached, meaning
anything after a `goto` or `stop` up to the next label; and it removes a
`goto` that jumps to the very next line and labels that nothing jumps
to. Division is never deleted even when its result is unused, because it
can fail at run time.

The two halves run one after the other, up to five times, until a round
changes nothing.

### 4.6 name.asm and name.opt.asm

The target code: plain 8086 assembly for a COM program, so it starts
with `org 100h` and ends with `int 21h`. Unlike the other text files it
is not laid out as a table, because assembly is not one thing per line.
There are no comments in it. Each quadruple becomes one group of
instructions, the groups are separated by a blank line, and they are in
the same order as the `.tac` file, so the two can be read side by side.

```
org 100h

    mov ax, 8
    mov size, ax

    mov ax, i
    mov bx, size
    cmp ax, bx
    jl yes0
    mov ax, 0
    jmp done0
yes0:
    mov ax, 1
done0:
    mov t1, ax

    mov ax, t1
    cmp ax, 0
    je L1

    mov ah, 4ch
    int 21h
```

The four groups above are the quadruples `copy , 8 , - , size`,
`lt , i , size , t1`, `iffalse , t1 , L1 , -` and `stop`.

The translation is one to one: a quadruple always becomes the same group
of instructions, and nothing is kept in a register from one quadruple to
the next. `ax` holds the left operand, `bx` the right, and the answer
goes straight back to memory. Only basic instructions are used: `mov`,
`add`, `sub`, `imul`, `idiv`, `neg`, `cmp`, `jmp` and the conditional
jumps.

A comparison has no single instruction that gives 0 or 1, so it is done
with a jump over two `mov` instructions, as above. Each one uses a fresh
pair of labels, `yes0` and `done0`, then `yes1` and `done1`, and so on.

Every variable and every temporary gets one word in the data at the end
of the file, and an array gets `dw n dup(0)`. An index is doubled with
`add bx, bx` because a word is two bytes, and the element is reached
with `mov ax, [a + bx]`.

`name.opt.asm` is the same program after the second code generator,
which keeps track of what is already in `ax` and `bx` and drops a `mov`
that would load a value the register still holds. After `mov t1, ax` the
register still holds `t1`, so a following `mov ax, t1` is not needed.
What a register holds is forgotten at every label and every jump,
because the next instruction may be reached from somewhere else. This
removes 4 instructions from search, 7 from primes and 12 from average.
It is the file that gets assembled.

Printing uses three short routines written into the file: `print_int`
divides by ten and pushes the digits, `print_str` is DOS function 9, and
`print_nl` writes carriage return and line feed. A `char` is printed as
a character with DOS function 2 instead. Because the routines are part
of the generated file, the assembly is complete on its own and can be
assembled and run as it stands.

The target machine keeps every value in one 16 bit word, so the wider
types are generated as words. `real` is the one type the generator does
not produce code for, because floating point needs the 8087
coprocessor. A real operation is skipped rather than written out
wrongly, and the compiler lists every quadruple it skipped on the
screen. The earlier parts of the compiler still check `real` fully, and
none of the three example programs uses it.

### 4.7 name.lst and name.com

The last part is the assembler, which turns the assembly into the bytes
of a COM program. `name.lst` shows the work: the address of each
instruction, the bytes it became, and the instruction itself.

```
ADDRESS , BYTES , INSTRUCTION
-----------------------------------
0100 , B8 08 00           , mov ax, 8
0103 , A3 60 02           , mov size, ax
0106 , BB 00 00           , mov bx, 0
0109 , 01 DB              , add bx, bx
010B , B8 0E 00           , mov ax, 14
010E , 89 87 62 02        , mov [a + bx], ax
-----------------------------------
total bytes = 424
```

`name.com` is the same bytes with nothing else around them, which is all
a COM program is: DOS loads the file at address 0100h and jumps to the
first byte. That is why the assembly starts with `org 100h`, and why the
addresses in the listing start there.

It assembles in two passes. The first pass walks the file and works out
how long every instruction is, which gives the address of every label
and every variable; these go in a name table. The second pass walks the
file again and writes the bytes, looking each name up in that table.
Two passes are needed because a `jmp` can point at a label further down
the file, whose address is not known the first time it is read. Filling
those addresses in is the linking step, and because a COM program is one
piece with no relocation, it is the whole of it.

One thing the 8086 cannot do is a conditional jump to a faraway label:
`je` and the rest can only reach 127 bytes. The assembler therefore
writes a conditional jump as the opposite jump over a long unconditional
one, so `je L1` becomes `jne` three bytes forward, then `jmp L1`. That
always reaches, whatever the distance.

---

## 5. Git Repository

Student ID: BSCS23029

Repository: https://github.com/Afraz1a/compiler-project

Shared with umarsuleman@gmail.com and mscs24052@itu.edu.pk.

```
compiler-project/
    c/Makefile
    c/src/main.c           the driver
    c/src/util.c           memory, lists, text, bytes
    c/src/report.c         errors and warnings
    c/src/lexer.c          phase 1
    c/src/parser.c         phase 2
    c/src/semantic.c       phase 3
    c/src/codegen.c        phase 4, three address code
    c/src/target.c         phase 4, assembly, and code gen 2
    c/src/optimizer.c      phase 5
    c/src/assembler.c      phase 6
    c/build/               the files the C compiler writes
    python/                the same compiler written in Python
    python/build/          the files the Python compiler writes
    examples/search.citu
    examples/primes.citu
    examples/average.citu
    doc/Citu_Compiler.md
    doc/Citu_Compiler.pdf
    build/
```
