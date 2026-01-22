# cnettool - Pure C Network Testing Tool

CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -std=c99
LDFLAGS =

SRCDIR = src
BINDIR = bin
OBJDIR = obj

# Source files
SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(SOURCES))
TARGET = $(BINDIR)/cnettool

.PHONY: all clean test help

all: dirs $(TARGET)

dirs:
	@mkdir -p $(BINDIR)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf $(OBJDIR) $(BINDIR)

test:
	@echo "No tests defined yet"

help:
	@echo "cnettool - Network testing tool"
	@echo ""
	@echo "Usage: $(TARGET) <command> [options]"
	@echo ""
	@echo "Commands:"
	@echo "  udp send    Send UDP packets"
	@echo "  tcp connect TCP connection test"
	@echo ""
	@echo "Use $(TARGET) <command> -h for command-specific help"
