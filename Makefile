CC = gcc
CFLAGS = -Wall -Wextra
SRC = src/main.c src/server.c src/http.c src/files.c src/mime.c

minihttpd: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@

.PHONY: clean

clean:
	rm -f minihttpd