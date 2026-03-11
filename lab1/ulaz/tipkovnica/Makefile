debug ?= 1

CFLAGS = -MMD -D DEBUG=$(debug)

SRCS = tipkovnica.c
OBJS = $(SRCS:.c=.o)
DEPS = $(SRCS:.c=.d)

all: $(OBJS)

clean:
	rm -f $(OBJS) $(DEPS)

-include $(DEPS)