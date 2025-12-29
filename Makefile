CC = gcc
CFLAGS = -Wall -Wextra -std=c11

TARGET = oshell

SRC = main.c utils.c executor.c builtins.c variables.c path.c parser.c signals.c
OBJ = $(SRC:.c=.o)

all: compile run clean

compile: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

%.o: %.c oshell.h  #for any change in .c file it must recompile
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all compile run clean #to tell that these are not files but commands
