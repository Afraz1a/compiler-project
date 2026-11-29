sizes = {
    "char": ("DB", "BYTE", 1),
    "int16": ("DW", "WORD", 2),
    "uint16": ("DW", "WORD", 2),
    "int32": ("DD", "DWORD", 4),
    "uint32": ("DD", "DWORD", 4),
    "real": ("DQ", "QWORD", 8),
}

signed = {"char": True, "int16": True, "uint16": False,
          "int32": True, "uint32": False, "real": True}

setcc = {"lt": "SETL", "le": "SETLE", "gt": "SETG", "ge": "SETGE",
         "eq": "SETE", "ne": "SETNE"}

setcc_unsigned = {"lt": "SETB", "le": "SETBE", "gt": "SETA", "ge": "SETAE",
                  "eq": "SETE", "ne": "SETNE"}

arith = {"add": "FADDP", "sub": "FSUBP", "mul": "FMULP", "div": "FDIVP"}

compares = ["lt", "le", "gt", "ge", "eq", "ne"]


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
        self.temps = []
        self.texts = []
        self.consts = {}
        self.out = []

    def type_of(self, x):
        if x in self.types:
            return self.types[x]
        if is_charlit(x):
            return "char"
        if is_number(x) and "." in x:
            return "real"
        return "int32"

    def is_real_quad(self, q):
        op, a, b = q[0], q[1], q[2]
        if op in arith:
            return self.type_of(a) == "real" or self.type_of(b) == "real"
        if op in compares:
            return self.type_of(a) == "real" or self.type_of(b) == "real"
        if op == "neg":
            return self.type_of(a) == "real"
        return False

    def want_const(self, x, as_real):
        if not is_literal(x):
            return
        key = (x, as_real)
        if key not in self.consts:
            self.consts[key] = "c%d" % len(self.consts)

    # ---------------- pass one ----------------
    def analyse(self):
        for q in self.code:
            op, a, b, r = q
            if op == "alloc":
                self.arrays[r] = (a, int(b))
                self.types[r] = a
                continue
            if op == "write" and is_text(a):
                if a not in self.texts:
                    self.texts.append(a)
                continue

            if op == "copy":
                self.set_type(r, self.type_of(a))
            elif op in arith:
                self.set_type(r, "real" if self.is_real_quad(q) else "int32")
            elif op == "mod":
                self.set_type(r, "int32")
            elif op == "neg":
                self.set_type(r, self.type_of(a))
            elif op in compares or op == "not":
                self.set_type(r, "int32")
            elif op == "load":
                self.set_type(r, self.arrays[a][0])

            if self.is_real_quad(q):
                self.want_const(a, True)
                self.want_const(b, True)

    def set_type(self, name, datatype):
        if name in self.arrays:
            return
        if name not in self.types:
            self.types[name] = datatype
            self.temps.append(name)

    # ---------------- helpers ----------------
    def say(self, text):
        self.out.append("    " + text)

    def load_int(self, x, reg):
        if is_literal(x):
            self.say("MOV %s, %s" % (reg, x))
            return
        t = self.type_of(x)
        pointer, width = sizes[t][1], sizes[t][2]
        if width == 4:
            self.say("MOV %s, %s PTR [%s]" % (reg, pointer, x))
        else:
            move = "MOVSX" if signed[t] else "MOVZX"
            self.say("%s %s, %s PTR [%s]" % (move, reg, pointer, x))

    def store_int(self, name):
        t = self.type_of(name)
        width = sizes[t][2]
        part = {1: "AL", 2: "AX", 4: "EAX"}[width]
        self.say("MOV %s PTR [%s], %s" % (sizes[t][1], name, part))

    def push_fpu(self, x):
        if is_literal(x):
            self.say("FLD QWORD PTR [%s]" % self.consts[(x, True)])
            return
        if self.type_of(x) == "real":
            self.say("FLD QWORD PTR [%s]" % x)
            return
        self.load_int(x, "EAX")
        self.say("MOV DWORD PTR [itemp], EAX")
        self.say("FILD DWORD PTR [itemp]")

    def put_bool(self, r):
        self.say("MOVZX EAX, AL")
        self.store_int(r)

    # ---------------- pass two ----------------
    def generate(self):
        self.analyse()
        self.data()
        self.body()
        return self.out

    def data(self):
        self.out.append("; target code for the Citu compiler")
        self.out.append("; one group of instructions per quadruple")
        self.out.append("")
        self.out.append(".386")
        self.out.append(".MODEL SMALL")
        self.out.append(".STACK 100h")
        self.out.append("")
        self.out.append("EXTRN print_int:PROC")
        self.out.append("EXTRN print_real:PROC")
        self.out.append("EXTRN print_str:PROC")
        self.out.append("EXTRN print_nl:PROC")
        self.out.append("")
        self.out.append(".DATA")

        for name, (datatype, length) in self.arrays.items():
            directive = sizes[datatype][0]
            start = "0.0" if datatype == "real" else "0"
            if length > 1:
                self.out.append("    %-10s %s %d DUP(%s)"
                                % (name, directive, length, start))
            else:
                self.out.append("    %-10s %s %s" % (name, directive, start))

        for name in self.temps:
            datatype = self.types[name]
            directive = sizes[datatype][0]
            start = "0.0" if datatype == "real" else "0"
            self.out.append("    %-10s %s %s" % (name, directive, start))

        for (value, as_real), label in self.consts.items():
            if is_charlit(value):
                value = str(ord(value[1:-1]))
            if as_real and "." not in value:
                value = value + ".0"
            self.out.append("    %-10s DQ %s" % (label, value))

        for i, text in enumerate(self.texts):
            self.out.append("    %-10s DB %s, '$'" % ("msg%d" % i, text))

        self.out.append("    %-10s DD 0" % "itemp")
        self.out.append("")
        self.out.append(".CODE")
        self.out.append("MAIN PROC")
        self.say("MOV AX, @DATA")
        self.say("MOV DS, AX")

    def body(self):
        for q in self.code:
            op, a, b, r = q
            if op == "alloc":
                continue
            self.out.append("")
            self.out.append("; " + self.show(q))
            getattr(self, "do_" + op)(a, b, r)
        self.out.append("MAIN ENDP")
        self.out.append("END MAIN")

    @staticmethod
    def show(q):
        return " , ".join(q)

    # ---------------- one method per opcode ----------------
    def do_copy(self, a, b, r):
        if self.type_of(r) == "real":
            self.push_fpu(a)
            self.say("FSTP QWORD PTR [%s]" % r)
        else:
            self.load_int(a, "EAX")
            self.store_int(r)

    def binary(self, op, a, b, r):
        if self.is_real_quad([op, a, b, r]):
            self.push_fpu(a)
            self.push_fpu(b)
            self.say("%s ST(1), ST" % arith[op])
            self.say("FSTP QWORD PTR [%s]" % r)
            return
        self.load_int(a, "EAX")
        self.load_int(b, "EBX")
        if op == "add":
            self.say("ADD EAX, EBX")
        elif op == "sub":
            self.say("SUB EAX, EBX")
        elif op == "mul":
            self.say("IMUL EAX, EBX")
        else:
            self.divide(a, b)
        self.store_int(r)

    def divide(self, a, b):
        if signed[self.type_of(a)] and signed[self.type_of(b)]:
            self.say("CDQ")
            self.say("IDIV EBX")
        else:
            self.say("XOR EDX, EDX")
            self.say("DIV EBX")

    def do_add(self, a, b, r):
        self.binary("add", a, b, r)

    def do_sub(self, a, b, r):
        self.binary("sub", a, b, r)

    def do_mul(self, a, b, r):
        self.binary("mul", a, b, r)

    def do_div(self, a, b, r):
        self.binary("div", a, b, r)

    def do_mod(self, a, b, r):
        self.load_int(a, "EAX")
        self.load_int(b, "EBX")
        self.divide(a, b)
        self.say("MOV EAX, EDX")
        self.store_int(r)

    def do_neg(self, a, b, r):
        if self.type_of(r) == "real":
            self.push_fpu(a)
            self.say("FCHS")
            self.say("FSTP QWORD PTR [%s]" % r)
        else:
            self.load_int(a, "EAX")
            self.say("NEG EAX")
            self.store_int(r)

    def do_not(self, a, b, r):
        self.load_int(a, "EAX")
        self.say("CMP EAX, 0")
        self.say("SETE AL")
        self.put_bool(r)

    def compare(self, op, a, b, r):
        if self.is_real_quad([op, a, b, r]):
            self.push_fpu(b)
            self.push_fpu(a)
            self.say("FCOMPP")
            self.say("FSTSW AX")
            self.say("SAHF")
            self.say("%s AL" % setcc_unsigned[op])
            self.put_bool(r)
            return
        self.load_int(a, "EAX")
        self.load_int(b, "EBX")
        self.say("CMP EAX, EBX")
        table = setcc
        if not signed[self.type_of(a)] or not signed[self.type_of(b)]:
            table = setcc_unsigned
        self.say("%s AL" % table[op])
        self.put_bool(r)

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
        datatype, _ = self.arrays[a]
        pointer, width = sizes[datatype][1], sizes[datatype][2]
        self.load_int(b, "EBX")
        if datatype == "real":
            self.say("FLD QWORD PTR [%s + EBX*8]" % a)
            self.say("FSTP QWORD PTR [%s]" % r)
            return
        if width == 4:
            self.say("MOV EAX, %s PTR [%s + EBX*4]" % (pointer, a))
        else:
            move = "MOVSX" if signed[datatype] else "MOVZX"
            self.say("%s EAX, %s PTR [%s + EBX*%d]"
                     % (move, pointer, a, width))
        self.store_int(r)

    def do_store(self, a, b, r):
        datatype, _ = self.arrays[r]
        pointer, width = sizes[datatype][1], sizes[datatype][2]
        self.load_int(a, "EBX")
        if datatype == "real":
            self.push_fpu(b)
            self.say("FSTP QWORD PTR [%s + EBX*8]" % r)
            return
        self.load_int(b, "EAX")
        part = {1: "AL", 2: "AX", 4: "EAX"}[width]
        self.say("MOV %s PTR [%s + EBX*%d], %s" % (pointer, r, width, part))

    def do_label(self, a, b, r):
        self.out.append("%s:" % a)

    def do_goto(self, a, b, r):
        self.say("JMP %s" % a)

    def do_iffalse(self, a, b, r):
        self.load_int(a, "EAX")
        self.say("CMP EAX, 0")
        self.say("JE %s" % b)

    def do_iftrue(self, a, b, r):
        self.load_int(a, "EAX")
        self.say("CMP EAX, 0")
        self.say("JNE %s" % b)

    def do_write(self, a, b, r):
        if is_text(a):
            self.say("MOV EDX, OFFSET msg%d" % self.texts.index(a))
            self.say("CALL print_str")
        elif self.type_of(a) == "real":
            self.push_fpu(a)
            self.say("CALL print_real")
        else:
            self.load_int(a, "EAX")
            self.say("CALL print_int")

    def do_line(self, a, b, r):
        self.say("CALL print_nl")

    def do_stop(self, a, b, r):
        self.say("MOV AH, 4Ch")
        self.say("INT 21h")


def generate(code):
    return Target(code).generate()


def write_target(lines, path):
    out = open(path, "w")
    for line in lines:
        out.write(line + "\n")
    out.close()
