arith = ["add", "sub", "mul", "div", "mod"]
compares = ["lt", "le", "gt", "ge", "eq", "ne"]
enders = ["goto", "iffalse", "iftrue", "stop"]


def is_number(x):
    body = x[1:] if x.startswith("-") else x
    return body.isdigit()


def number(x):
    return int(x)


def reads(q):
    op = q[0]
    if op == "copy":
        return ["arg1"]
    if op in arith or op in compares:
        return ["arg1", "arg2"]
    if op in ["neg", "not"]:
        return ["arg1"]
    if op == "load":
        return ["arg2"]
    if op == "store":
        return ["arg1", "arg2"]
    if op in ["iffalse", "iftrue", "write"]:
        return ["arg1"]
    return []


def defines(q):
    op = q[0]
    if op == "copy" or op == "neg" or op == "not" or op == "load" \
            or op in arith or op in compares:
        return q[3]
    return None


def slot(q, field):
    return {"arg1": 1, "arg2": 2}[field]


def fold(op, a, b):
    x, y = number(a), number(b)
    if op == "add":
        return x + y
    if op == "sub":
        return x - y
    if op == "mul":
        return x * y
    if op == "div":
        if y == 0:
            return None
        return int(x / y)
    if op == "mod":
        if y == 0:
            return None
        return x % y
    if op == "lt":
        return 1 if x < y else 0
    if op == "le":
        return 1 if x <= y else 0
    if op == "gt":
        return 1 if x > y else 0
    if op == "ge":
        return 1 if x >= y else 0
    if op == "eq":
        return 1 if x == y else 0
    if op == "ne":
        return 1 if x != y else 0
    return None


class Optimizer:
    def __init__(self, code):
        self.code = [list(q) for q in code]
        self.before = len(self.code)
        self.counts = {
            "folded constants": 0,
            "simplified": 0,
            "copies propagated": 0,
            "copies joined up": 0,
            "dead instructions": 0,
            "unreachable instructions": 0,
            "jumps removed": 0,
            "labels removed": 0,
        }
        self.variables = [q[3] for q in self.code if q[0] == "alloc"]

    def run(self):
        for _ in range(5):
            mark = self.picture()
            self.blocks_pass()
            self.coalesce_pass()
            self.dead_pass()
            self.unreachable_pass()
            self.jump_pass()
            if self.picture() == mark:
                break
        self.after = len(self.code)
        return self.code

    def picture(self):
        return [" , ".join(q) for q in self.code]

    def leaders(self):
        marks = {0}
        for i, q in enumerate(self.code):
            if q[0] == "label":
                marks.add(i)
            if q[0] in enders and i + 1 < len(self.code):
                marks.add(i + 1)
        order = sorted(marks)
        out = []
        for n, start in enumerate(order):
            end = order[n + 1] if n + 1 < len(order) else len(self.code)
            out.append((start, end))
        return out

    # optimizer 1: inside one basic block
    def blocks_pass(self):
        for start, end in self.leaders():
            known = {}
            for i in range(start, end):
                q = self.code[i]

                for field in reads(q):
                    here = slot(q, field)
                    if q[here] in known:
                        q[here] = known[q[here]]
                        self.counts["copies propagated"] += 1

                self.fold_one(q)
                self.simplify_one(q)

                target = defines(q)
                if target is not None:
                    for key in list(known):
                        if key == target or known[key] == target:
                            del known[key]
                    if q[0] == "copy" and q[1] != target:
                        known[target] = q[1]

    def fold_one(self, q):
        if q[0] == "neg" and is_number(q[1]):
            q[0], q[1], q[2] = "copy", str(-number(q[1])), "-"
            self.counts["folded constants"] += 1
            return
        if q[0] == "not" and is_number(q[1]):
            q[0], q[1], q[2] = "copy", "0" if number(q[1]) else "1", "-"
            self.counts["folded constants"] += 1
            return
        if q[0] not in arith and q[0] not in compares:
            return
        if not (is_number(q[1]) and is_number(q[2])):
            return
        value = fold(q[0], q[1], q[2])
        if value is None:
            return
        q[0], q[1], q[2] = "copy", str(value), "-"
        self.counts["folded constants"] += 1

    def simplify_one(self, q):
        op, a, b = q[0], q[1], q[2]
        keep = None
        if op == "add" and b == "0":
            keep = a
        elif op == "add" and a == "0":
            keep = b
        elif op == "sub" and b == "0":
            keep = a
        elif op == "mul" and b == "1":
            keep = a
        elif op == "mul" and a == "1":
            keep = b
        elif op == "mul" and (a == "0" or b == "0"):
            keep = "0"
        elif op == "div" and b == "1":
            keep = a
        if keep is not None:
            q[0], q[1], q[2] = "copy", keep, "-"
            self.counts["simplified"] += 1

    # optimizer 2: over the whole list
    def coalesce_pass(self):
        """`add i 1 t` then `copy t - i` becomes `add i 1 i`.

        Only when the temporary is read nowhere else, so nothing can see
        the value the copy was carrying.
        """
        seen = {}
        for q in self.code:
            for field in reads(q):
                key = q[slot(q, field)]
                seen[key] = seen.get(key, 0) + 1

        drop = set()
        for i in range(len(self.code) - 1):
            here, after = self.code[i], self.code[i + 1]
            target = defines(here)
            if target is None or target in self.variables:
                continue
            if after[0] != "copy" or after[1] != target:
                continue
            if seen.get(target, 0) != 1:
                continue
            if after[3] in self.variables or defines(after) is not None:
                here[3] = after[3]
                drop.add(i + 1)
                self.counts["copies joined up"] += 1

        if drop:
            self.code = [q for i, q in enumerate(self.code)
                         if i not in drop]

    def dead_pass(self):
        used = set()
        for q in self.code:
            for field in reads(q):
                used.add(q[slot(q, field)])
            if q[0] == "store":
                used.add(q[3])
            if q[0] == "load":
                used.add(q[1])
        kept = []
        for q in self.code:
            target = defines(q)
            alive = target is None or target in used \
                or target in self.variables or q[0] in ["div", "mod"]
            if not alive:
                self.counts["dead instructions"] += 1
                continue
            kept.append(q)
        self.code = kept

    def unreachable_pass(self):
        kept = []
        dropping = False
        for q in self.code:
            if q[0] == "label":
                dropping = False
            if dropping:
                self.counts["unreachable instructions"] += 1
                continue
            kept.append(q)
            if q[0] in ["goto", "stop"]:
                dropping = True
        self.code = kept

    def jump_pass(self):
        kept = []
        i = 0
        while i < len(self.code):
            q = self.code[i]
            follows = self.code[i + 1] if i + 1 < len(self.code) else None
            if q[0] == "goto" and follows is not None \
                    and follows[0] == "label" and follows[1] == q[1]:
                self.counts["jumps removed"] += 1
                i = i + 1
                continue
            kept.append(q)
            i = i + 1
        self.code = kept

        wanted = set()
        for q in self.code:
            if q[0] == "goto":
                wanted.add(q[1])
            if q[0] in ["iffalse", "iftrue"]:
                wanted.add(q[2])
        kept = []
        for q in self.code:
            if q[0] == "label" and q[1] not in wanted:
                self.counts["labels removed"] += 1
                continue
            kept.append(q)
        self.code = kept


def optimize(code):
    worker = Optimizer(code)
    worker.run()
    return worker.code, worker.counts


def write_report(counts, before, after, path):
    out = open(path, "w")
    out.write("WHAT WAS DONE , HOW MANY\n")
    out.write("-----------------------------------\n")
    for name in sorted(counts):
        out.write(name + " , " + str(counts[name]) + "\n")
    out.write("-----------------------------------\n")
    out.write("instructions before = " + str(before) + "\n")
    out.write("instructions after = " + str(after) + "\n")
    out.close()
