CC := cc
CFLAGS := -std=c17 -Wall -Wextra -pedantic -O2
LDFLAGS :=
TARGET := transport
OBJ := main.o net.o helper.o window.o

.PHONY: all clean distclean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS)

main.o: main.c net.h helper.h window.h
	$(CC) $(CFLAGS) -c $< -o $@

net.o: net.c net.h
	$(CC) $(CFLAGS) -c $< -o $@

helper.o: helper.c helper.h net.h
	$(CC) $(CFLAGS) -c $< -o $@

window.o: window.c window.h net.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ)

distclean: clean
	rm -f $(TARGET)
