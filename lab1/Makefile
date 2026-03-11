debug ?= 1

CFLAGS = -MMD -D DEBUG=$(debug)
LDFLAGS = -O3
LDLIBS =

SUBDIRS = ulaz obrada izlaz

PROG = prog
OBJS = main.o

all: $(PROG)

$(PROG): subdirs $(OBJS)
	gcc $(LDFLAGS) $(OBJS) ulaz/*.o ulaz/*/*.o obrada/*.o obrada/*/*.o obrada/*/*/*.o izlaz/*.o izlaz/*/*.o $(LDLIBS) -o $(PROG)

subdirs:
	for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir debug=$(debug); \
	done

run: $(PROG)
	./$(PROG)

clean:
	rm -f *.o *.d $(PROG)
	for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir clean; \
	done

-include main.d