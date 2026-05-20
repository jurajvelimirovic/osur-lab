/*! Dynamic memory allocator - O(1) complexity header */

#ifndef _O1_H_
#define _O1_H_

#include <stdlib.h>


int malloc0_init(size_t total_size);

void *malloc0(size_t size);
int free0(void *ptr);
void malloc0_print_state(void);
void malloc0_print_info(void);
size_t malloc0_get_size(void *ptr);

void malloc0_shutdown(void);

#endif