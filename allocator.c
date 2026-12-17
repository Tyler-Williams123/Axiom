#include "config.h"
#include "allocator.h"
#include "free_list.h"

struct Allocator{
    FreeList free_list;
    void* memory;
};

static Allocator allocator;

void allocator_init(){
    void* memory = malloc(HEAP_SIZE);
    if (memory == NULL){
        return (Allocator){0};
    }
    ((u8*)memory)[0] = 1;
    ((u8*)memory)[HEAP_SIZE - 1] = 1;

    allocator.free_list = free_list_init();
   
    if(free_list_is_null(&allocator.free_list)){
        return (Allocator){0};
    }

    allocator.memory = memory;
    free_list_add(&allocator.free_list, (u8*)memory + 1, HEAP_SIZE - 2);
}

void allocator_destroy(){
    free_list_free(&allocator.free_list);
    free(allocator.memory);
}

void* request(u64 size){
    return free_list_request(&allocator.free_list, size);
}

void release(void* memory){
    free_list_free_block(&allocator.free_list, memory);
}