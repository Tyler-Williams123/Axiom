#pragma once
#include "ints.h"

typedef struct Allocator Allocator;

/**
 * @brief initializes the allocator
 */
void allocator_init();
/**
 * @brief destroys the allocator
 */
void allocator_destroy();

/**
 * @brief returns a pointer to a memory block of the specified size
 * @param size the size of the block to be retrieved
 * @return a void pointer to the block of memory
 * @note memory will be aligned to the nearest 8 bytes
 */
void* request(u64 size);

/**
 * @brief frees the memory at memory
 * @param memory the memory to be freed
 */
void release(void* memory);