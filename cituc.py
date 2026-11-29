import os
import sys

from citu.lexer import scan, write_tokens
from citu.parser import parse, write_tree
from citu.semantic import check, write_symbols
from citu.codegen import generate, write_code
from citu.target import generate as generate_target, write_target

filename = "examples/search.citu"
if len(sys.argv) > 1:
    filename = sys.argv[1]

name = os.path.splitext(os.path.basename(filename))[0]
folder = "build"
if not os.path.isdir(folder):
    os.makedirs(folder)

code = open(filename).read()
errors = []

tokens = scan(code, errors)
write_tokens(tokens, folder + "/" + name + ".tokens")

tree = parse(tokens, errors)
checker = check(tree, errors)
write_tree(tree, folder + "/" + name + ".tree")
write_symbols(checker, folder + "/" + name + ".symbols")

quads = []
target = []
skipped = []
if not errors:
    quads = generate(tree, checker.table)
    write_code(quads, folder + "/" + name + ".tac")
    target, skipped = generate_target(quads)
    write_target(target, folder + "/" + name + ".asm")

print("input file :", filename)
print("tokens :", len(tokens))
print("symbols :", len(checker.table))
print("instructions :", len(quads))
print("target lines :", len(target))
if skipped:
    print("not generated :", len(skipped),
          "real operations need the 8087")
    for line in skipped:
        print("  ", line)

if errors:
    print("errors :", len(errors))
    for line, col, phase, message in sorted(errors):
        print("  line", line, ":", phase, "error :", message)
else:
    print("errors : 0")

if checker.warnings:
    print("warnings :", len(checker.warnings))
    for line, col, phase, message in sorted(checker.warnings):
        print("  line", line, ":", phase, "warning :", message)
else:
    print("warnings : 0")
