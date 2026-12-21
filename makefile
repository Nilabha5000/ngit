CC = gcc
#CFLAGS = -Wall -Wextra -g
LDFLAGS = -lz -lcrypto

SOURCES = main.c index.c object.c compression.c obj_map.c hash.c obj_list.c tree.c
TARGET = ngit

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(SOURCES) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
