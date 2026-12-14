CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
SOURCES = src/util.c src/report.c src/lexer.c src/main.c
OUT = cituc.exe

all: $(OUT)

$(OUT): $(SOURCES)
	$(CC) $(CFLAGS) -o $(OUT) $(SOURCES)

clean:
	rm -f $(OUT)
