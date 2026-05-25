CC = gcc

CFLAGS = -Wall -Wextra

SOURCE_FILES = src/main.c src/server.c src/http.c src/files.c src/mime.c

OUTPUT_FILE = minihttpd

all:
	$(CC) $(CFLAGS) $(SOURCE_FILES) -o $(OUTPUT_FILE)

clean:
	rm -f $(OUTPUT_FILE)