CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
SOURCES = src/util.c src/report.c src/lexer.c src/parser.c \
          src/semantic.c src/codegen.c src/optimizer.c src/target.c \
          src/assembler.c src/main.c
OUT = cituc.exe

all: $(OUT)

$(OUT): $(SOURCES)
	$(CC) $(CFLAGS) -o $(OUT) $(SOURCES)

clean:
	rm -f $(OUT)
