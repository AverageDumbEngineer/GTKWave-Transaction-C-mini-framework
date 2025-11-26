CC := gcc
CC_FLAGS := -I ./include

PREFIX := build
SRC := src

TARGET=i2c_filter
FILTERS=filters

_OBJECTS := linked_list.o main.o traces_gtkwave.o $(TARGET).o
OBJECTS = $(patsubst %,$(PREFIX)/%,$(_OBJECTS))

all: build main.exe

run: all
	./build/main.exe

build:
	mkdir $(PREFIX)

main.exe: $(OBJECTS)
	$(CC) $(CC_FLAGS) -o $(PREFIX)/main.exe $^

$(PREFIX)/$(TARGET).o: $(FILTERS)/$(TARGET).c
	$(CC) $(CC_FLAGS) -c $^ -o $@

$(PREFIX)/%.o: $(SRC)/%.c
	$(CC) $(CC_FLAGS) -c $^ -o $@


clean:
	rm -rf build

.PHONY: clean