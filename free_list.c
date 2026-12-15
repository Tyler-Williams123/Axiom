#include <stdlib.h>
#include <stdio.h>
#include "ints.h"
#include "free_list.h"

#define BOUNDERY_TAG_SIZE (16)
#define META_DATA_MEMORY (BOUNDERY_TAG_SIZE * 2)
#define MIN_DATA (META_DATA_MEMORY + 8)

typedef struct{
    u64 size;
    void* memory;
}FreeBlock;

typedef struct FreeListNode FreeListNode;

struct FreeListNode{
    FreeBlock block;
    FreeListNode* prev;
    FreeListNode* next;
};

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
        printf("Failed to allocate memory for FreeList");
        return NULL;
    }
    list->head = NULL;
    list->tail = NULL;
    return list;
}

void free_list_free(FreeList* list){
    if(list == NULL){
        printf("cannot free NULL list for free_list_free");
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
        printf("Invalid parameters for free_list_add");
        return NULL;
    }
    else if(memory == NULL){
        printf("Memory pointer is NULL in free_list_add");
        return NULL;
    }
    else if(size <= 0){
        printf("Size <= 0 invalid for free_list_add");
        return NULL;
    }

    FreeListNode* new_node = (FreeListNode*)malloc(sizeof(FreeListNode));
    if(new_node == NULL){
        printf("Failed to allocate memory for FreeListNode");
        return NULL;
    }

    ((BounderyTag*)memory)->size = size | 1;
    ((BounderyTag*)memory)->node = (FreeListNode*)new_node;

    BounderyTag* footer = (BounderyTag*)((u8*)memory + BOUNDERY_TAG_SIZE + size);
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

    return new_node;
}

void* free_list_request(FreeList* list, u64 size){
    size = size + (8 - size % 8) % 8;
    if(list == NULL){
        printf("Cannot request from NULL list for free_list_request");
        return NULL;
    }
    else if(size <= 0){
        printf("Size <= 0 invalid for free_list_request");
        return NULL;
    }

    FreeListNode* current = list->head;

    while(current != NULL){
        if(current->block.size >= size){
            void* memory = current->block.memory;

            if(current->prev == NULL){
                list->head = current->next;
                current->next->prev = NULL;
            } else {
                current->prev->next = current->next;
                current->next->prev = current->prev;
            }

            if(current == list->tail){
                list->tail = current->prev;
                current->prev = NULL;
            }

            void* new_node;
            if(current->block.size - (size + META_DATA_MEMORY) > MIN_DATA){
                new_node = free_list_add(list,
                                         (void*)((u8*)memory + size + META_DATA_MEMORY),
                                         current->block.size - (size + META_DATA_MEMORY));
            }

            ((BounderyTag*)memory)->size = size;
            ((BounderyTag*)memory)->node = NULL;

            BounderyTag* footer = (BounderyTag*)((u8*)memory + size + BOUNDERY_TAG_SIZE);
            footer->size = size;
            footer->node = NULL;

            return (u8*)memory + BOUNDERY_TAG_SIZE;
        }
        current = current->next;
    }

    printf("No suitable block found in free_list_request");
    return NULL;
}

/**
 * @brief merges two free blocks into one block
 * @param list the list to merge blocks in
 * @param unfreed_block pointer to the user data in the unfreed block
 * @param freed_block pointer to the user data in the freed block
 * @param freed_on_left true if the freed block is on the left
 * @return pointer to the user data of the combined block
 */
void* _merge_blocks(FreeList* list, void* unfreed_block, void* freed_block, b8 freed_on_left){
    BounderyTag* freed_meta_data = ((BounderyTag*)((u8*)freed_block - BOUNDERY_TAG_SIZE));
    BounderyTag* unfreed_meta_data = ((BounderyTag*)((u8*)unfreed_block - BOUNDERY_TAG_SIZE));

    FreeListNode* node = freed_meta_data->node;
    
    if(node->prev == NULL){
        list->head = node->next;
        node->next->prev = NULL;
    } else {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }
    
    if(node == list->tail){
        list->tail = node->prev;
        node->prev = NULL;
    }

    u64 size = freed_meta_data->size + unfreed_meta_data->size + META_DATA_MEMORY;

    if(freed_on_left){
        freed_meta_data->size = size;
        ((BounderyTag*)((u8*)unfreed_meta_data + unfreed_meta_data->size + BOUNDERY_TAG_SIZE))->size = size;
    }
    else{
        unfreed_meta_data->size = size;
        ((BounderyTag*)((u8*)freed_meta_data + freed_meta_data->size + BOUNDERY_TAG_SIZE))->size = size;
    }

    return freed_on_left ? freed_block : unfreed_block;
}

void free_list_free_block(FreeList* list, void* memory){
    memory = (u8*)memory - BOUNDERY_TAG_SIZE;
    BounderyTag* meta_data = ((BounderyTag*)memory);

    BounderyTag* prev = (BounderyTag*)((u8*)memory - BOUNDERY_TAG_SIZE);
    BounderyTag* next = (BounderyTag*)((u8*)memory + META_DATA_MEMORY + meta_data->size);

    b8 merged = FALSE;
    if (prev->size & (u64)1){
        memory = _merge_blocks(list, memory + BOUNDERY_TAG_SIZE, (u8*)prev - prev->size, TRUE);
        memory = (u8*)memory - BOUNDERY_TAG_SIZE;
        merged = TRUE;
    }
    if (next->size & (u64)1){
        memory = _merge_blocks(list, memory + BOUNDERY_TAG_SIZE, (u8*)next + BOUNDERY_TAG_SIZE, FALSE);
        memory = (u8*)memory - BOUNDERY_TAG_SIZE;
        merged = TRUE;
    }

    meta_data = ((BounderyTag*)memory);

    free_list_add(list, memory + BOUNDERY_TAG_SIZE, meta_data->size);
}