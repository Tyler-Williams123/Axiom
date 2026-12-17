#pragma once

typedef struct FreeListNode FreeListNode;

typedef struct{
    FreeListNode* head;
    FreeListNode* tail;
}FreeList;

/**
 * @brief Initializes a new FreeList.
 * @return A pointer to the newly initialized FreeList, or NULL if initialization fails.
 */
FreeList free_list_init();

/**
 * @brief Frees all nodes in the FreeList and the list itself.
 * @param list The FreeList to free.
 */
void free_list_free(FreeList* list);

/**
 * @brief Adds a free block to the FreeList.
 * @param list The FreeList to add the block to.
 * @param memory A pointer to the users memory.
 * @param size The size of the user memory in the memory block.
 * @return returns a void* to the node created
 */
void* free_list_add(FreeList* list, void* memory, u64 size);

/**
 * @brief Requests a free block of memory from the FreeList.
 * @param list The FreeList to request the block from.
 * @param size The size of the memory block to request.
 * @return A pointer to the requested memory block (specificaly user data), or NULL if no suitable block is available.
 */
void* free_list_request(FreeList* list, u64 size);

/**
 * @brief frees the block of memory residing at memory back to the free list and coalesces adjacent blocks.
 * @param memory pointer to the users data in the block to be freed.
 */
void free_list_free_block(FreeList* list, void* memory);


static inline b8 free_list_is_null(FreeList* list){
    return list->head == (FreeListNode*)1 && list->tail == (FreeListNode*)1;
}