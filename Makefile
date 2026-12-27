CC = cc
CFLAGS = -Wall -Wextra -std=gnu11

shell: shell.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f shell log.txt

.PHONY: clean
