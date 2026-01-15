# Makefile for etc2vgm - ETC/COP/SAA to VGM Converter

CC = gcc
# Get data segment address from linker
CFLAGS = -O2 -I../players/inc -I../players/src -I../drivers/inc -Wno-int-to-pointer-cast -Wno-incompatible-pointer-types -Wno-discarded-qualifiers -Wno-logical-not-parentheses
LDFLAGS =

TARGET = etc2vgm.exe
SRCS = main.c roboplay_adapter.c etc_wrapper.c etc_patched.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "Build complete: $(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	@echo "Clean complete"

test: $(TARGET)
	@echo "Testing with Lizard.cop..."
	./$(TARGET) ../cop-good/Lizard.cop Lizard.vgm
	@echo "Test complete"

debug: debug_electron.exe

debug_electron.exe: debug_electron.o roboplay_adapter.o etc_wrapper.o etc_patched.o
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "Build complete: debug_electron.exe"

.PHONY: all clean test debug
