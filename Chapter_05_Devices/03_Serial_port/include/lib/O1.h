/*! O(1) memory allocator - fixed block sizes with bitmap tracking */

#pragma once

#include <types/basic.h>

void *malloc0_init(void *segment, size_t size);
void *malloc0(size_t size);
int free0(void *ptr);
size_t malloc0_get_size(void *ptr);
void malloc0_print_state(void);
void malloc0_print_info(void);
void malloc0_shutdown(void);
