CROSS_COMPILE ?= arm-none-linux-gnueabi-
CC            := $(CROSS_COMPILE)gcc
STRIP         := $(CROSS_COMPILE)strip
CFLAGS        ?= -Os -Wall -Wextra -I../lms2012/source -I../c_ui/source

TARGET := ../lms2012/Linux_AM1808/sys/bootsplash
SRCS   := source/main.c

all: $(TARGET)

$(TARGET): $(SRCS) ../lms2012/source/lms2012.h ../c_ui/source/mindstorms.xbm ../c_ui/source/normal_font.xbm
	$(CC) $(CFLAGS) -o $@ $(SRCS)
	$(STRIP) $@

clean:
	rm -f $(TARGET)

.PHONY: all clean
