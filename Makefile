CC = gcc
CFLAGS = -Wall -pthread
TARGET = p5

all: $(TARGET)

$(TARGET): p5.c
	$(CC) $(CFLAGS) -o $(TARGET) p5.c

clean:
	rm -f $(TARGET)