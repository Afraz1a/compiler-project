origin = 0x100

reg16 = {"ax": 0, "cx": 1, "dx": 2, "bx": 3}
reg8 = {"al": 0, "cl": 1, "dl": 2, "bl": 3, "ah": 4, "ch": 5, "dh": 6,
        "bh": 7}

short_jump = {"je": 0x74, "jne": 0x75, "jl": 0x7C, "jge": 0x7D,
              "jle": 0x7E, "jg": 0x7F}

opposite = {"je": "jne", "jne": "je", "jl": "jge", "jge": "jl",
            "jle": "jg", "jg": "jle"}


class Problem(Exception):
    pass


def word(value):
    value = value & 0xFFFF
    return [value & 0xFF, (value >> 8) & 0xFF]


def is_number(text):
    body = text[1:] if text.startswith("-") else text
    if body.lower().endswith("h"):
        return all(c in "0123456789abcdefABCDEF" for c in body[:-1]) \
            and len(body) > 1
    return body.isdigit()


def number(text):
    sign = 1
    if text.startswith("-"):
        sign, text = -1, text[1:]
    if text.lower().endswith("h"):
        return sign * int(text[:-1], 16)
    return sign * int(text)


def is_char(text):
    return len(text) == 3 and text[0] == "'" and text[2] == "'"


def split_line(line):
    body = line.strip()
    if ";" in body:
        body = body[:body.index(";")].strip()
    return body


class Assembler:
    def __init__(self, lines):
        self.lines = lines
        self.names = set()
        self.where = {}
        self.listing = []

    # ---------- reading the file ----------
    def pieces(self, body):
        if " " not in body:
            return body, ""
        head, rest = body.split(" ", 1)
        return head, rest.strip()

    def is_data(self, body):
        head, rest = self.pieces(body)
        return rest.startswith("dw ") or rest.startswith("db ")

    def collect(self):
        for line in self.lines:
            body = split_line(line)
            if not body or body == "org 100h":
                continue
            if body.endswith(":"):
                self.names.add(body[:-1])
            elif body.endswith(" proc"):
                self.names.add(body[:-5])
            elif self.is_data(body):
                self.names.add(self.pieces(body)[0])

    # ---------- how long is each line ----------
    def size(self, body):
        if body.endswith(":") or body.endswith(" proc") \
                or body.endswith(" endp") or body == "org 100h":
            return 0

        if self.is_data(body):
            head, rest = self.pieces(body)
            kind, tail = self.pieces(rest)
            if kind == "db":
                return len(self.text_bytes(tail))
            if "dup(" in tail:
                return 2 * number(tail.split(" ")[0])
            return 2

        name, rest = self.pieces(body)
        parts = [p.strip() for p in rest.split(",")] if rest else []

        if name == "mov":
            return self.mov_size(parts)
        if name in ("add", "sub", "cmp"):
            if name == "add" and parts[0] in reg8:
                return 3
            if parts[1] in reg16:
                return 2
            return 3
        if name in ("imul", "idiv", "div", "neg"):
            return 2
        if name == "cwd":
            return 1
        if name == "inc":
            return 1
        if name in ("push", "pop"):
            return 1
        if name == "ret":
            return 1
        if name == "int":
            return 2
        if name == "jmp":
            return 3
        if name in short_jump:
            return 5
        if name == "call":
            return 3
        if name == "loop":
            return 2
        raise Problem("cannot assemble: " + body)

    def mov_size(self, parts):
        left, right = parts[0], parts[1]
        if left in reg8:
            return 2 if right not in reg8 else 2
        if left in reg16:
            if right.startswith("offset "):
                return 3
            if is_number(right) or is_char(right):
                return 3
            if right.startswith("["):
                return 4 if "+" in right else (3 if left == "ax" else 4)
            return 3 if left == "ax" else 4
        if left.startswith("["):
            return 4
        return 3 if right == "ax" else 4

    # ---------- turning one line into bytes ----------
    def text_bytes(self, tail):
        if not (tail.startswith("'") and tail.endswith("'")):
            raise Problem("db needs quoted text: " + tail)
        return [ord(c) for c in tail[1:-1]]

    def address(self, name):
        if name not in self.where:
            raise Problem("unknown name: " + name)
        return self.where[name]

    def value_of(self, text):
        if is_number(text):
            return number(text)
        if is_char(text):
            return ord(text[1])
        if text.startswith("offset "):
            return self.address(text[7:].strip())
        return self.address(text)

    def emit(self, body, here):
        if body.endswith(":") or body.endswith(" proc") \
                or body.endswith(" endp") or body == "org 100h":
            return []

        if self.is_data(body):
            head, rest = self.pieces(body)
            kind, tail = self.pieces(rest)
            if kind == "db":
                return self.text_bytes(tail)
            if "dup(" in tail:
                count = number(tail.split(" ")[0])
                fill = number(tail[tail.index("(") + 1:tail.index(")")])
                out = []
                for _ in range(count):
                    out = out + word(fill)
                return out
            return word(number(tail))

        name, rest = self.pieces(body)
        parts = [p.strip() for p in rest.split(",")] if rest else []

        if name == "mov":
            return self.mov(parts)
        if name == "add":
            return self.add_sub_cmp(0x01, 0x05, 0x00, parts)
        if name == "sub":
            return self.add_sub_cmp(0x29, 0x2D, 0x05, parts)
        if name == "cmp":
            return self.add_sub_cmp(0x39, 0x3D, 0x07, parts)
        if name == "imul":
            return [0xF7, 0xC0 | (5 << 3) | reg16[parts[0]]]
        if name == "idiv":
            return [0xF7, 0xC0 | (7 << 3) | reg16[parts[0]]]
        if name == "div":
            return [0xF7, 0xC0 | (6 << 3) | reg16[parts[0]]]
        if name == "neg":
            return [0xF7, 0xC0 | (3 << 3) | reg16[parts[0]]]
        if name == "cwd":
            return [0x99]
        if name == "inc":
            return [0x40 + reg16[parts[0]]]
        if name == "push":
            return [0x50 + reg16[parts[0]]]
        if name == "pop":
            return [0x58 + reg16[parts[0]]]
        if name == "ret":
            return [0xC3]
        if name == "int":
            return [0xCD, number(rest)]
        if name == "jmp":
            return [0xE9] + word(self.address(rest) - (here + 3))
        if name in short_jump:
            # 8086 has no long conditional jump, so the opposite jump
            # steps over a long unconditional one
            step = [short_jump[opposite[name]], 0x03]
            return step + [0xE9] + word(self.address(rest) - (here + 5))
        if name == "call":
            return [0xE8] + word(self.address(rest) - (here + 3))
        if name == "loop":
            gap = self.address(rest) - (here + 2)
            if gap < -128 or gap > 127:
                raise Problem("loop is too far: " + body)
            return [0xE2, gap & 0xFF]
        raise Problem("cannot assemble: " + body)

    def mov(self, parts):
        left, right = parts[0], parts[1]

        if left in reg8:
            if right in reg8:
                return [0x88, 0xC0 | (reg8[right] << 3) | reg8[left]]
            return [0xB0 + reg8[left], self.value_of(right) & 0xFF]

        if left in reg16:
            if right.startswith("["):
                inside = right[1:-1]
                if "+" in inside:
                    label = inside.split("+")[0].strip()
                    return [0x8B, 0x87 | (reg16[left] << 3)] \
                        + word(self.address(label))
                if left == "ax":
                    return [0xA1] + word(self.address(inside))
                return [0x8B, 0x06 | (reg16[left] << 3)] \
                    + word(self.address(inside))
            if right.startswith("offset ") or is_number(right) \
                    or is_char(right):
                return [0xB8 + reg16[left]] + word(self.value_of(right))
            if left == "ax":
                return [0xA1] + word(self.address(right))
            return [0x8B, 0x06 | (reg16[left] << 3)] \
                + word(self.address(right))

        if left.startswith("["):
            inside = left[1:-1]
            label = inside.split("+")[0].strip()
            return [0x89, 0x87 | (reg16[right] << 3)] \
                + word(self.address(label))

        if right == "ax":
            return [0xA3] + word(self.address(left))
        return [0x89, 0x06 | (reg16[right] << 3)] + word(self.address(left))

    def add_sub_cmp(self, with_reg, with_ax, digit, parts):
        left, right = parts[0], parts[1]
        if left in reg8:
            return [0x80, 0xC0 | (digit << 3) | reg8[left],
                    self.value_of(right) & 0xFF]
        if right in reg16:
            return [with_reg, 0xC0 | (reg16[right] << 3) | reg16[left]]
        if left == "ax":
            return [with_ax] + word(self.value_of(right))
        raise Problem("cannot assemble: " + left + ", " + right)

    # ---------- the two passes ----------
    def assemble(self):
        self.collect()

        here = origin
        plan = []
        for line in self.lines:
            body = split_line(line)
            if not body:
                continue
            if body.endswith(":"):
                self.where[body[:-1]] = here
            elif body.endswith(" proc"):
                self.where[body[:-5]] = here
            elif self.is_data(body):
                self.where[self.pieces(body)[0]] = here
            plan.append((body, here))
            here = here + self.size(body)

        image = []
        for body, spot in plan:
            chunk = self.emit(body, spot)
            if chunk:
                self.listing.append((spot, chunk, body))
            image = image + chunk
        return image


def assemble(lines):
    worker = Assembler(lines)
    return worker.assemble(), worker.listing


def write_program(image, path):
    out = open(path, "wb")
    out.write(bytearray(image))
    out.close()


def write_listing(listing, path):
    out = open(path, "w")
    out.write("ADDRESS , BYTES , INSTRUCTION\n")
    out.write("-----------------------------------\n")
    for spot, chunk, body in listing:
        text = " ".join("%02X" % b for b in chunk)
        out.write("%04X , %-18s , %s\n" % (spot, text, body))
    out.write("-----------------------------------\n")
    out.write("total bytes = " + str(sum(len(c) for _, c, _ in listing))
              + "\n")
    out.close()
