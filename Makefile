CC = gcc

CFLAGS = -Wall -Wextra

SOURCE_FILES = src/main.c src/server.c

OUTPUT_FILE = minihttpd

all:
	$(CC) $(CFLAGS) $(SOURCE_FILES) -o $(OUTPUT_FILE)

clean:
	rm -f $(OUTPUT_FILE)