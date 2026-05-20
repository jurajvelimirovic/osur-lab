#include <stdio.h>
#include <api/prog_info.h>
#include <lib/O1.h>

void print_pool_state(void)
{
	printf("  [32B] [64B] [128B] [256B] [512B] [1KB]\n");
	printf("  ----  ----  -----  -----  -----  ----\n");
}

int malloc_test()
{
	void *ptrs[32];
	int i, count;
	
	printf("O(1) Allocator Test\n");
	printf("===========================================\n\n");
	
	printf("Starting allocations of 100-byte blocks (go to 128B pool)\n");
	print_pool_state();
	
	count = 0;
	for (i = 0; i < 32; i++) {
		ptrs[i] = malloc0(100);
		if (ptrs[i] == NULL) {
			printf("\nAllocation %d FAILED - pool exhausted!\n", i + 1);
			printf("Successfully allocated %d blocks before running out of memory.\n", count);
			break;
		}
		count++;
		printf("  [%2d] Allocated %p\n", i + 1, ptrs[i]);
	}
	
	printf("\nFinal state: %d allocations successful\n", count);
	
	/* Free half and show reusing same blocks */
	printf("\nFreeing first %d blocks...\n", count / 2);
	for (i = 0; i < count / 2; i++) {
		free0(ptrs[i]);
		printf("  [%2d] Freed %p\n", i + 1, ptrs[i]);
		ptrs[i] = NULL;
	}
	
	printf("\nRe-allocating in freed slots...\n");
	for (i = 0; i < count / 2; i++) {
		ptrs[i] = malloc0(100);
		if (ptrs[i] != NULL) {
			printf("  [%2d] Re-allocated %p\n", i + 1, ptrs[i]);
		}
	}
	
	/* Cleanup */
	printf("\nCleaning up...\n");
	for (i = 0; i < count; i++) {
		if (ptrs[i] != NULL) {
			free0(ptrs[i]);
			ptrs[i] = NULL;
		}
	}
	
	printf("\nTest complete!\n");
	
	return 0;
}
