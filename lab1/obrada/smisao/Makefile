debug ?= 1

CFLAGS = -MMD -D DEBUG=$(debug)

SUBDIRS = dublje na-brzinu

SRCS = smisao.c
OBJS = $(SRCS:.c=.o)
DEPS = $(SRCS:.c=.d)

all: subdirs $(OBJS)

subdirs:
	for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir debug=$(debug); \
	done

clean:
	rm -f $(OBJS) $(DEPS)
	for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir clean; \
	done

-include $(DEPS)