import os
import sys

from citu.lexer import scan, write_tokens
from citu.parser import parse, write_tree
from citu.semantic import check, write_symbols
from citu.codegen import generate, write_code
from citu.optimizer import optimize, write_report
from citu.target import generate as generate_target, write_target
from citu.assembler import assemble, write_program, write_listing, Problem

filename = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "..", "examples", "search.citu")
if len(sys.argv) > 1:
    filename = sys.argv[1]

name = os.path.splitext(os.path.basename(filename))[0]
here = os.path.dirname(os.path.abspath(__file__))
folder = os.path.join(here, "build")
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
better = []
plain = []
tuned = []
image = []
skipped = []
saved = 0
counts = {}

if not errors:
    quads = generate(tree, checker.table)
    write_code(quads, folder + "/" + name + ".tac")

    better, counts = optimize(quads)
    write_code(better, folder + "/" + name + ".opt.tac")
    write_report(counts, len(quads), len(better),
                 folder + "/" + name + ".report")

    plain, skipped, ignore = generate_target(quads)
    write_target(plain, folder + "/" + name + ".asm")

    tuned, skipped, saved = generate_target(better, True)
    write_target(tuned, folder + "/" + name + ".opt.asm")

    try:
        image, listing = assemble(tuned)
        write_program(image, folder + "/" + name + ".com")
        write_listing(listing, folder + "/" + name + ".lst")
    except Problem as trouble:
        print("assembler :", trouble)

print("input file :", filename)
print("tokens :", len(tokens))
print("symbols :", len(checker.table))
print("instructions :", len(quads))
print("after optimizer :", len(better))
print("target lines :", len(plain))
print("after code gen 2 :", len(tuned), "(" + str(saved) + " loads removed)")
print("program bytes :", len(image))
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
