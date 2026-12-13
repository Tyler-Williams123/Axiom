#include "ints.h"
#include "free_list.h"

#define META_DATA_FRONT (16)
#define META_DATA_MEMORY (META_DATA_FRONT * 2)
#define MIN_DATA (META_DATA_MEMORY + 8)

typedef struct{
    u64 size;
    void* memory;
}FreeBlock;

typedef struct{
    FreeBlock block;
    FreeListNode* prev;
    FreeListNode* next;
} FreeListNode;

struct FreeList{
    FreeListNode* head;
    FreeListNode* tail;
};

typedef struct{
    u64 size;
    FreeListNode* node;
}BounderyTag;

FreeList* free_list_init(){
    FreeList* list = (FreeList*)malloc(sizeof(FreeList));
    if(list == NULL){
        DEBUG_PRINT("Failed to allocate memory for FreeList");
        return NULL;
    }
    list->head = NULL;
    list->tail = NULL;
    return list;
}

void free_list_free(FreeList* list){
    if(list == NULL){
        DEBUG_PRINT("cannot free NULL list for free_list_free");
        return;
    }

    FreeListNode* current = list->head;
    while(current != NULL){
        FreeListNode* next_node = current->next;
        free(current);
        current = next_node;
    }
    free(list);
}

void* free_list_add(FreeList* list, void* memory, u64 size){
    if(list == NULL){
        DEBUG_PRINT("Invalid parameters for free_list_add");
        return;
    }
    else if(memory == NULL){
        DEBUG_PRINT("Memory pointer is NULL in free_list_add");
        return;
    }
    else if(size <= 0){
        DEBUG_PRINT("Size <= 0 invalid for free_list_add");
        return;
    }

    FreeListNode* new_node = (FreeListNode*)malloc(sizeof(FreeListNode));
    if(new_node == NULL){
        DEBUG_PRINT("Failed to allocate memory for FreeListNode");
        return NULL;
    }

    ((BounderyTag*)memory)->size = size | 1;
    ((BounderyTag*)memory)->node = (FreeListNode*)new_node;

    BounderyTag* footer = (BounderyTag*)((u8*)memory + size);
    footer->size = size | 1;
    footer->node = (FreeListNode*)new_node;

    new_node->block.memory = memory;
    new_node->block.size = size;
    new_node->prev = list->tail;
    new_node->next = NULL;

    if(list->head == NULL){
        list->head = new_node;
        list->tail = new_node;
    } else {
        list->tail->next = new_node;
        list->tail = new_node;
    }

    return &new_node;
}

void* free_list_request(FreeList* list, u64 size){
    size = size + (8 - size % 8) % 8;
    if(list == NULL){
        DEBUG_PRINT("Cannot request from NULL list for free_list_request");
        return NULL;
    }
    else if(size <= 0){
        DEBUG_PRINT("Size <= 0 invalid for free_list_request");
        return NULL;
    }

    FreeListNode* current = list->head;

    while(current != NULL){
        if(current->block.size >= size){
            void* memory = current->block.memory;
            ((u64*)memory)[0] = size | (u64)1;
            ((u64*)memory)[size] = size | (u64)1;

            if(current->prev == NULL){
                list->head = current->next;
            } else {
                current->prev->next = current->next;
            }

            if(current == list->tail){
                list->tail = current->prev;
            }

            void* new_node;
            if(current->block.size > MIN_DATA){
                new_node = free_list_add(list,
                                         (void*)((u8*)memory + size + META_DATA_MEMORY),
                                         current->block.size - (size + META_DATA_MEMORY));
            }

            ((BounderyTag*)memory)->size = size;
            ((BounderyTag*)memory)->node = NULL;

            BounderyTag* footer = (BounderyTag*)((u8*)memory + size + META_DATA_MEMORY);
            footer->size = size;
            footer->node = NULL;

            return (u8*)memory + META_DATA_FRONT;
        }
        current = current->next;
    }

    DEBUG_PRINT("No suitable block found in free_list_request");
    return NULL;
}

/**
 * @brief merges two free blocks into one block
 * @param list the list to merge blocks in
 * @param unfreed_block pointer to the user data in the unfreed block
 * @param freed_block pointer to the user data in the freed block
 * @param freed_on_left true if the freed block is on the left
 */
void _merge_blocks(FreeList* list, void* unfreed_block, void* freed_block, b8 freed_on_left){
    BounderyTag* freed_meta_data = ((BounderyTag*)((u8*)freed_block - META_DATA_FRONT));
    BounderyTag* unfreed_meta_data = ((BounderyTag*)((u8*)unfreed_block - META_DATA_FRONT));

    FreeListNode* node = freed_meta_data->node;
    
    if(node->prev == NULL){
        list->head = node->next;
    } else {
        node->prev->next = node->next;
    }
    
    if(node == list->tail){
        list->tail = node->prev;
    }

    u64 size = freed_meta_data->size + unfreed_meta_data->size + META_DATA_MEMORY;

    free_list_add(list, freed_on_left ? freed_block : unfreed_block, size);
}

void free_list_free_block(FreeList* list, void* memory){
    memory = (u8*)memory - META_DATA_FRONT;
    BounderyTag meta_data = *((BounderyTag*)memory);

    BounderyTag* prev = (BounderyTag*)((u8*)memory - META_DATA_FRONT);
    BounderyTag* next = (BounderyTag*)((u8*)memory + META_DATA_MEMORY + meta_data.size + META_DATA_FRONT);

    b8 merged = FALSE;
    if (prev->size & (u64)1){
        _merge_blocks(list, memory, (u8*)prev - prev->size, TRUE);
        merged = TRUE;
    }
    if (next->size & (u64)1){
        _merge_blocks(list, memory, (u8*)next + next->size, FALSE);
        merged = TRUE;
    }

    if(!merged){
        free_list_add(list, memory, meta_data.size);
    }
}