#pragma once

typedef struct FreeList FreeList;

/**
 * @brief Initializes a new FreeList.
 * @return A pointer to the newly initialized FreeList, or NULL if initialization fails.
 */
FreeList* free_list_init();

/**
 * @brief Adds a free block to the FreeList.
 * @param list The FreeList to add the block to.
 * @param memory A pointer to the memory block.
 * @param size The size of the memory block.
 */
void free_list_add(FreeList* list, void* memory, u64 size);

/**
 * @brief Frees all nodes in the FreeList and the list itself.
 * @param list The FreeList to free.
 */
void free_list_free(FreeList* list);

/**
 * @brief Requests a free block of memory from the FreeList.
 * @param list The FreeList to request the block from.
 * @param size The size of the memory block to request.
 * @return A pointer to the requested memory block, or NULL if no suitable block is available.
 */
void* free_list_request(FreeList* list, u64 size);