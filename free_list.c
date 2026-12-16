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

/**
 * @note size is user data size
 */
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

    BounderyTag* header = (BounderyTag*)((u8*)memory - BOUNDERY_TAG_SIZE);
    header->size = size | 1;
    header->node = (FreeListNode*)new_node;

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

    return new_node;
}

/**
 * @brief removes node from list
 * @param list the list to remove node fro,
 * @param node the node to remove
 */
void _remove_node(FreeList* list, FreeListNode* node){
    if(list->head->next == NULL){
        list->head = NULL;
        list->tail = NULL;
        
        free(node);
        return;
    }
    
    if(node->prev){
        node->prev->next = node->next;
    }
    else{
        list->head = node->next;
    }

    if(node->next){
        node->next->prev = node->prev;
    }
    else{
        list->tail = node->prev;
    }

    free(node);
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

            if(current->block.size > MIN_DATA + size + META_DATA_MEMORY){
                free_list_add(list,
                              (void*)((u8*)memory + size + META_DATA_MEMORY),
                              current->block.size - (size + META_DATA_MEMORY));
            }
            else{
                size = current->block.size;
            }

            _remove_node(list, current);

            BounderyTag* header = memory - BOUNDERY_TAG_SIZE;
            header->size = size;
            header->node = NULL;

            BounderyTag* footer = (BounderyTag*)((u8*)memory + size);
            footer->size = size;
            footer->node = NULL;

            return (u8*)memory + BOUNDERY_TAG_SIZE;
        }
        current = current->next;
    }

    printf("No suitable block found in free_list_request");
    return NULL;
}

void free_list_free_block(FreeList* list, void* memory){
    BounderyTag* meta_data = ((BounderyTag*)((u8*)memory - BOUNDERY_TAG_SIZE));

    BounderyTag* prev = (BounderyTag*)((u8*)meta_data - BOUNDERY_TAG_SIZE);
    BounderyTag* next = (BounderyTag*)((u8*)meta_data + META_DATA_MEMORY + meta_data->size);

    u64 size = meta_data->size;
    if (prev->size & (u64)1){
        memory = (u8*)memory - META_DATA_MEMORY - (prev->size & ~(u64)1);
        size += META_DATA_MEMORY + (prev->size & ~(u64)1);
        _remove_node(list, prev->node);
    }
    if (next->size & (u64)1){
        size += META_DATA_MEMORY + (next->size & ~(u64)1);
        _remove_node(list, next->node);
    }

    free_list_add(list, memory, size);
}
