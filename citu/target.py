jumps = {"lt": "jl", "le": "jle", "gt": "jg", "ge": "jge",
         "eq": "je", "ne": "jne"}

arith = ["add", "sub", "mul", "div", "mod"]
compares = ["lt", "le", "gt", "ge", "eq", "ne"]

routines = [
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
]


def is_text(x):
    return x.startswith('"')


def is_charlit(x):
    return x.startswith("'")


def is_number(x):
    body = x[1:] if x.startswith("-") else x
    return body.replace(".", "", 1).isdigit()


def is_literal(x):
    return is_number(x) or is_charlit(x)


class Target:
    def __init__(self, code):
        self.code = code
        self.arrays = {}
        self.types = {}
        self.names = []
        self.texts = []
        self.out = []
        self.skipped = []
        self.marks = 0

    def type_of(self, x):
        if x in self.types:
            return self.types[x]
        if is_charlit(x):
            return "char"
        if is_number(x) and "." in x:
            return "real"
        return "int32"

    def is_real(self, q):
        op, a, b = q[0], q[1], q[2]
        if op in arith or op in compares:
            return self.type_of(a) == "real" or self.type_of(b) == "real"
        if op in ["copy", "neg"]:
            return self.type_of(a) == "real"
        return False

    def analyse(self):
        for q in self.code:
            op, a, b, r = q
            if op == "alloc":
                self.arrays[r] = int(b)
                self.types[r] = a
                self.names.append(r)
                continue
            if op == "write" and is_text(a) and a not in self.texts:
                self.texts.append(a)
            if op in ["copy", "neg", "load"] or op in arith or \
                    op in compares or op == "not":
                if r not in self.types:
                    kind = "int32"
                    if op in ["copy", "neg"]:
                        kind = self.type_of(a)
                    if op == "load":
                        kind = self.types.get(a, "int32")
                    if op in arith and self.is_real(q):
                        kind = "real"
                    self.types[r] = kind
                    self.names.append(r)

    def say(self, text):
        self.out.append("    " + text)

    def value(self, x, reg):
        if is_charlit(x):
            self.say("mov %s, %s" % (reg, x))
        elif is_literal(x):
            self.say("mov %s, %s" % (reg, x))
        else:
            self.say("mov %s, %s" % (reg, x))

    def generate(self):
        self.analyse()
        self.out.append("org 100h")
        self.body()
        self.out.append("")
        for line in routines:
            self.out.append(line)
        self.out.append("")
        self.data()
        return self.out

    def body(self):
        for q in self.code:
            op, a, b, r = q
            if op == "alloc":
                continue
            if self.is_real(q):
                self.skipped.append(" , ".join(q))
                continue
            self.out.append("")
            getattr(self, "do_" + op)(a, b, r)

    def data(self):
        for name in self.names:
            if name in self.arrays and self.arrays[name] > 1:
                self.out.append("%-10s dw %d dup(0)"
                                % (name, self.arrays[name]))
            else:
                self.out.append("%-10s dw 0" % name)
        for i, text in enumerate(self.texts):
            body = text[1:-1]
            self.out.append("%-10s db '%s$'" % ("msg%d" % i, body))

    # one method for each quadruple
    def do_copy(self, a, b, r):
        self.value(a, "ax")
        self.say("mov %s, ax" % r)

    def do_add(self, a, b, r):
        self.value(a, "ax")
        self.value(b, "bx")
        self.say("add ax, bx")
        self.say("mov %s, ax" % r)

    def do_sub(self, a, b, r):
        self.value(a, "ax")
        self.value(b, "bx")
        self.say("sub ax, bx")
        self.say("mov %s, ax" % r)

    def do_mul(self, a, b, r):
        self.value(a, "ax")
        self.value(b, "bx")
        self.say("imul bx")
        self.say("mov %s, ax" % r)

    def do_div(self, a, b, r):
        self.value(a, "ax")
        self.say("cwd")
        self.value(b, "bx")
        self.say("idiv bx")
        self.say("mov %s, ax" % r)

    def do_mod(self, a, b, r):
        self.value(a, "ax")
        self.say("cwd")
        self.value(b, "bx")
        self.say("idiv bx")
        self.say("mov %s, dx" % r)

    def do_neg(self, a, b, r):
        self.value(a, "ax")
        self.say("neg ax")
        self.say("mov %s, ax" % r)

    def do_not(self, a, b, r):
        self.value(a, "ax")
        self.say("cmp ax, 0")
        self.answer("je", r)

    def answer(self, jump, r):
        yes = "yes%d" % self.marks
        done = "done%d" % self.marks
        self.marks = self.marks + 1
        self.say("%s %s" % (jump, yes))
        self.say("mov ax, 0")
        self.say("jmp %s" % done)
        self.out.append("%s:" % yes)
        self.say("mov ax, 1")
        self.out.append("%s:" % done)
        self.say("mov %s, ax" % r)

    def compare(self, op, a, b, r):
        self.value(a, "ax")
        self.value(b, "bx")
        self.say("cmp ax, bx")
        self.answer(jumps[op], r)

    def do_lt(self, a, b, r):
        self.compare("lt", a, b, r)

    def do_le(self, a, b, r):
        self.compare("le", a, b, r)

    def do_gt(self, a, b, r):
        self.compare("gt", a, b, r)

    def do_ge(self, a, b, r):
        self.compare("ge", a, b, r)

    def do_eq(self, a, b, r):
        self.compare("eq", a, b, r)

    def do_ne(self, a, b, r):
        self.compare("ne", a, b, r)

    def do_load(self, a, b, r):
        self.value(b, "bx")
        self.say("add bx, bx")
        self.say("mov ax, [%s + bx]" % a)
        self.say("mov %s, ax" % r)

    def do_store(self, a, b, r):
        self.value(a, "bx")
        self.say("add bx, bx")
        self.value(b, "ax")
        self.say("mov [%s + bx], ax" % r)

    def do_label(self, a, b, r):
        self.out.append("%s:" % a)

    def do_goto(self, a, b, r):
        self.say("jmp %s" % a)

    def do_iffalse(self, a, b, r):
        self.value(a, "ax")
        self.say("cmp ax, 0")
        self.say("je %s" % b)

    def do_iftrue(self, a, b, r):
        self.value(a, "ax")
        self.say("cmp ax, 0")
        self.say("jne %s" % b)

    def do_write(self, a, b, r):
        if is_text(a):
            self.say("mov dx, offset msg%d" % self.texts.index(a))
            self.say("call print_str")
        elif self.type_of(a) == "char":
            self.value(a, "ax")
            self.say("mov dl, al")
            self.say("mov ah, 2")
            self.say("int 21h")
        else:
            self.value(a, "ax")
            self.say("call print_int")

    def do_line(self, a, b, r):
        self.say("call print_nl")

    def do_stop(self, a, b, r):
        self.say("mov ah, 4ch")
        self.say("int 21h")


def peephole(lines):
    """Code Gen 2: drop a load of a value the register already holds.

    What is in ax and bx is forgotten at a label, a jump, a call and at
    anything that changes a register in a way this pass does not follow,
    because the next instruction may be reached from somewhere else.
    """
    out = []
    holds = {}
    removed = 0
    forget = ("j", "call", "int", "loop", "ret", "imul", "idiv", "div",
              "cwd", "neg", "inc", "pop", "push", "add", "sub")

    for line in lines:
        body = line.strip()

        if body == "":
            out.append(line)
            continue

        if body.endswith(":"):
            holds = {}
            out.append(line)
            continue

        if body.startswith("mov "):
            left, right = body[4:].split(", ", 1)
            if left in ("ax", "bx") and holds.get(left) == right:
                removed = removed + 1
                continue
            if left in ("ax", "bx"):
                holds[left] = right
            elif right in ("ax", "bx"):
                holds[right] = left
            else:
                for key in list(holds):
                    if holds[key] == left:
                        del holds[key]
            out.append(line)
            continue

        if body.startswith(forget):
            if body.startswith("add bx, bx"):
                holds.pop("bx", None)
            elif body.startswith("j") or body.startswith("call") \
                    or body.startswith("loop") or body.startswith("ret") \
                    or body.startswith("int"):
                holds = {}
            else:
                holds.pop("ax", None)
                holds.pop("bx", None)
        out.append(line)

    return out, removed


def generate(code, smart=False):
    target = Target(code)
    lines = target.generate()
    removed = 0
    if smart:
        lines, removed = peephole(lines)
    return lines, target.skipped, removed


def write_target(lines, path):
    out = open(path, "w")
    for line in lines:
        out.write(line + "\n")
    out.close()
