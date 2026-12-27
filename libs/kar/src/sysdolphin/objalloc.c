#include <sysdolphin/objalloc.h>
#include <sysdolphin/initialize.h>

extern void* HSD_MemAlloc(u32 size);
extern s32 OSCheckHeap(OSHeapHandle heap);

extern s32 HSD_GetNbBits(u32 value);

HSD_ObjAllocData* HSD_ObjAllocDataList[2];

s32 HSD_ObjAllocAddFree(HSD_ObjAllocData* data, u32 num)
{
    u32 pool_end;
    u32 pool_size;
    u32 pool_start;

    if (data == NULL) {
        __assert("objalloc.c", 0xEE, "data");
    }
    pool_size = data->size * num;
    if (HSD_ObjHeap.top != 0) {
        u32 align = data->align;
        pool_end = HSD_ObjHeap.top + HSD_ObjHeap.size;
        pool_start = (HSD_ObjHeap.curr + align) & ~align;
        if (pool_start > pool_end) {
            return 0;
        }
        if (pool_end - pool_start < pool_size) {
            pool_size =
                pool_end - pool_start - (pool_end - pool_start) % data->size;
        }
        num = pool_size / data->size;
        if (num == 0) {
            return 0;
        }
        HSD_ObjHeap.curr = pool_start + pool_size;
        HSD_ObjHeap.remain = pool_end - HSD_ObjHeap.curr;
    } else {
        pool_start = (u32) HSD_MemAlloc(pool_size);
        if (pool_start == 0) {
            return 0;
        }
        HSD_ObjHeap.remain -= pool_size;
    }

    {
        int i;
        HSD_ObjAllocLink* link;
        for (i = 0; (unsigned) i < num - 1; i++) {
            link = (HSD_ObjAllocLink*) (pool_start + data->size * i);
            link->next =
                (HSD_ObjAllocLink*) (pool_start + data->size * (i + 1));
        }
        link = (HSD_ObjAllocLink*) (pool_start + data->size * i);
        link->next = data->freehead;
    }

    data->freehead = (HSD_ObjAllocLink*) pool_start;
    data->free += num;
    return num;
}

void* HSD_ObjAlloc(HSD_ObjAllocData* data)
{
    HSD_ObjAllocLink* obj;
    u32 remain;

    if (data->num_limit_flag && data->used >= data->num_limit) {
        return NULL;
    }

    if (data->heap_limit_flag) {
        if (data->heap_limit_num == -1) {
            if (HSD_ObjHeap.top != 0) {
                remain = HSD_ObjHeap.remain;
            } else {
                remain = OSCheckHeap(HSD_GetHeap());
            }

            if (remain <= data->heap_limit_size) {
                data->heap_limit_num = data->used + data->free;
            }
        } else {
            if (HSD_ObjHeap.top != 0) {
                remain = HSD_ObjHeap.remain;
            } else {
                remain = OSCheckHeap(HSD_GetHeap());
            }

            if (remain > data->heap_limit_size) {
                data->heap_limit_num = -1;
            }
        }

        if (data->used >= data->heap_limit_num) {
            return NULL;
        }
    }

    if (data->free == 0) {
        HSD_ObjAllocAddFree(data, 1);
        if (data->free == 0) {
            return NULL;
        }
    }

    obj = data->freehead;
    data->freehead = obj->next;
    data->used++;
    data->free--;
    if (data->used > data->peak) {
        data->peak = data->used;
    }

    return obj;
}

void HSD_ObjFree(HSD_ObjAllocData* data, void* obj)
{
    ((HSD_ObjAllocLink*) obj)->next = data->freehead;
    data->freehead = obj;
    data->free++;
    data->used--;
}

void HSD_ObjAllocInit(HSD_ObjAllocData* data, u32 size, u32 align)
{
    HSD_ObjAllocData** cur;
    HSD_ObjAllocData* entry;
    u32 aligned_size;

    if (data == NULL) {
        __assert("objalloc.c", 0x182, "data");
    }

    if (data != NULL) {
        cur = &HSD_ObjAllocDataList[0];
        while ((entry = *cur) != NULL) {
            if (entry == data) {
                *cur = entry->next;
            } else {
                cur = &entry->next;
            }
        }
    } else {
        HSD_ObjAllocDataList[0] = NULL;
    }

    memset(data, 0, sizeof(HSD_ObjAllocData));
    data->num_limit = -1;
    data->heap_limit_size = 0;
    data->heap_limit_num = -1;

    if (align > 0x20) {
        __assert("objalloc.c", 0x18D, "align <= 32");
    }
    if (HSD_GetNbBits(align) != 1) {
        __assert("objalloc.c", 0x18E, "HSD_GetNbBits(align) == 1");
    }

    data->align = align;
    aligned_size = (size + (data->align - 1)) & ~(data->align - 1);
    data->size = aligned_size;
    data->next = HSD_ObjAllocDataList[0];
    HSD_ObjAllocDataList[0] = data;
}

void _HSD_ObjAllocForgetMemory(void)
{
    HSD_ObjAllocDataList[0] = NULL;
}

objheap HSD_ObjHeap = { 0, 0, -1, -1 };
