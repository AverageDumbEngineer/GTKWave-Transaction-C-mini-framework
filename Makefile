CC := gcc
CC_FLAGS := -I ./include

PREFIX := build
SRC := src

_OBJECTS := linked_list.o main.o traces_gtkwave.o i2c_filter.o
OBJECTS = $(patsubst %,$(PREFIX)/%,$(_OBJECTS))

all: build main.exe

run: all
	./build/main.exe

build:
	mkdir $(PREFIX)

main.exe: $(OBJECTS)
	$(CC) $(CC_FLAGS) -o $(PREFIX)/main.exe $^

$(PREFIX)/%.o: $(SRC)/%.c
	$(CC) $(CC_FLAGS) -c $^ -o $@


clean:
	rm -rf build

.PHONY: clean