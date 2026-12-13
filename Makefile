CC=gcc
CFLAGS=-Wall -Wextra -std=c11 -O2
OUT=nbox

all:$(OUT)

$(OUT):container.c
	$(CC) $(CFLAGS) -o$(OUT) container.c

clean:
	rm -f $(OUT)
