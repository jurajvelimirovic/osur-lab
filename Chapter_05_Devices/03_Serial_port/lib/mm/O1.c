/*!  O(1) allocator with bitmap tracking */

#define _O1_C_
#include <lib/O1.h>
#include <lib/string.h>

#ifndef ASSERT
#include ASSERT_H
#endif

/* Predefined block sizes */
#define NUM_SIZES 6
static const size_t o1_block_sizes[NUM_SIZES] = { 32, 64, 128, 256, 512, 1024 };

/* Bitmap helper fns */
#define BITMAP_SET(bitmap, idx)    ((bitmap) |=  (1UL << (idx)))
#define BITMAP_CLR(bitmap, idx)    ((bitmap) &= ~(1UL << (idx)))
#define BITMAP_IS_SET(bitmap, idx) (((bitmap) >> (idx)) & 1UL)

typedef struct {
	uint32  *bitmap;     /* Free/used tracking */
	uint8   *memory;     /* Block pool */
	size_t   block_size; /* Size per block */
	int      num_blocks; /* Block count */
} o1_pool_t;

typedef struct {
	o1_pool_t pools[NUM_SIZES];
	uint8    *segment;   /* Memory segment */
	size_t    seg_size;  /* Segment size */
} o1_malloc_t;

static o1_malloc_t g_o1_manager;
static int g_o1_initialized = 0;

/* Find pool for size */
static int o1_find_size_index(size_t size)
{
	int i;
	for (i = 0; i < NUM_SIZES; i++)
		if (size <= o1_block_sizes[i])
			return i;
	return -1;
}

void *malloc0_init(void *segment, size_t size)
{
	int i;
	o1_pool_t *pool;
	size_t per_size, offset;
	uint8 *seg;
	
	if (g_o1_initialized || !segment || size == 0)
		return NULL;
	
	seg = (uint8 *)segment;
	g_o1_manager.segment = seg;
	g_o1_manager.seg_size = size;
	offset = 0;
	
	/* Allocate bitmaps first - each pool needs one bitmap word (32 blocks max) */
	size_t bitmap_area_size = NUM_SIZES * sizeof(uint32);
	if (offset + bitmap_area_size > size)
		return NULL;
	
	/* Setup pool bitmaps */
	for (i = 0; i < NUM_SIZES; i++) {
		g_o1_manager.pools[i].bitmap = (uint32 *)(seg + offset);
		memset(g_o1_manager.pools[i].bitmap, 0, sizeof(uint32));
		offset += sizeof(uint32);
	}
	
	/* Divide remaining memory equally among pools */
	per_size = (size - offset) / NUM_SIZES;
	
	for (i = 0; i < NUM_SIZES; i++) {
		pool = &g_o1_manager.pools[i];
		pool->block_size = o1_block_sizes[i];
		pool->num_blocks = per_size / pool->block_size;
		
		if (pool->num_blocks > 32)
			pool->num_blocks = 32;
		if (pool->num_blocks == 0)
			continue;
		
		pool->memory = seg + offset;
		offset += pool->block_size * pool->num_blocks;
	}
	
	g_o1_initialized = 1;
	return &g_o1_manager;
}

void *malloc0(size_t size)
{
	int idx, bit, block_idx;
	o1_pool_t *pool;
	
	if (!g_o1_initialized || size == 0)
		return NULL;
	
	/* Find suitable pool */
	idx = o1_find_size_index(size);
	if (idx < 0)
		return NULL;
	
	pool = &g_o1_manager.pools[idx];
	
	/* Search for free block */
	if (pool->bitmap[0] != 0xFFFFFFFFU) {
		for (bit = 0; bit < 32; bit++) {
			block_idx = bit;
			if (block_idx >= pool->num_blocks)
				break;
			
			if (!BITMAP_IS_SET(pool->bitmap[0], bit)) {
				BITMAP_SET(pool->bitmap[0], bit);
				return (uint8*)pool->memory + block_idx * pool->block_size;
			}
		}
	}
	
	return NULL;
}

int free0(void *ptr)
{
	int i, bitmap_bit, block_idx;
	o1_pool_t *pool;
	uint8 *ptr8, *mem_start, *mem_end;
	size_t offset;
	
	if (!g_o1_initialized || ptr == NULL)
		return -1;
	
	ptr8 = (uint8 *)ptr;
	
	/* Find owning pool */
	for (i = 0; i < NUM_SIZES; i++) {
		pool = &g_o1_manager.pools[i];
		mem_start = pool->memory;
		mem_end = pool->memory + pool->block_size * pool->num_blocks;
		
		if (ptr8 >= mem_start && ptr8 < mem_end) {
			offset = ptr8 - mem_start;
			block_idx = offset / pool->block_size;
			bitmap_bit = block_idx % 32;
			BITMAP_CLR(pool->bitmap[0], bitmap_bit);
			return 0;
		}
	}
	
	return -1;
}

size_t malloc0_get_size(void *ptr)
{
	int i;
	o1_pool_t *pool;
	uint8 *ptr8;
	
	if (!g_o1_initialized || ptr == NULL)
		return 0;
	
	ptr8 = (uint8 *)ptr;
	for (i = 0; i < NUM_SIZES; i++) {
		pool = &g_o1_manager.pools[i];
		if (ptr8 >= pool->memory && 
		    ptr8 < pool->memory + pool->block_size * pool->num_blocks)
			return pool->block_size;
	}
	return 0;
}

void malloc0_shutdown(void)
{
	if (!g_o1_initialized)
		return;
	
	/* Just reset - memory lives in segment */
	memset(&g_o1_manager, 0, sizeof(o1_malloc_t));
	g_o1_initialized = 0;
}

void malloc0_print_state(void)
{
	int i, bit, used;
	o1_pool_t *pool;
	uint32 bitmap_word;
	
	if (!g_o1_initialized)
		return;
	
	/* This would use kprintf in kernel context, but function is called
	   from user space so output happens via printf redirection */
	for (i = 0; i < NUM_SIZES; i++) {
		pool = &g_o1_manager.pools[i];
		if (pool->num_blocks == 0)
			continue;
		
		bitmap_word = pool->bitmap[0];
		used = 0;
		for (bit = 0; bit < pool->num_blocks; bit++)
			if (BITMAP_IS_SET(bitmap_word, bit))
				used++;
		
		/* Show pool state: size | used/total | bitmap visualization */
	}
}

void malloc0_print_info(void) { }
