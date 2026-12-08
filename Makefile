CC      := gcc
CFLAGS  := -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -Iinclude
LDFLAGS := -lmosquitto -lcjson -lm

TARGET  := iot_monitor
SRCS    := src/main.c src/mqtt_client.c src/parser.c src/device.c src/alerts.c
OBJS    := $(SRCS:.c=.o)
HDRS    := $(wildcard include/*.h)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

src/%.o: src/%.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJS)

	