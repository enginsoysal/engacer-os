#ifndef ENGACER_CXX_EH3_TABLE_H
#define ENGACER_CXX_EH3_TABLE_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    const uint8_t *image;
    uint32_t size;
    uint32_t state_count, unwind_map, try_count, try_map, ip_count, ip_map;
    int32_t unwind_help;
    uint32_t flags;
} cxx_eh3_table;

typedef struct {
    int32_t low, high, catch_high;
    uint32_t catch_count, catch_map;
} cxx_eh3_try;

typedef struct {
    uint32_t adjectives, type, callback;
    int32_t object_offset, parent_offset;
} cxx_eh3_catch;

static inline uint32_t cxx_eh3_word(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static inline int cxx_eh3_span(const cxx_eh3_table *table, uint32_t rva,
                               uint32_t count, uint32_t stride)
{
    return !count || (rva && rva < table->size && count <= (table->size-rva)/stride);
}

static inline int cxx_eh3_try_at(const cxx_eh3_table *table, uint32_t index,
                                 cxx_eh3_try *result)
{
    if (index >= table->try_count) return 0;
    const uint8_t *p = table->image + table->try_map + index*20;
    *result = (cxx_eh3_try){(int32_t)cxx_eh3_word(p), (int32_t)cxx_eh3_word(p+4),
                           (int32_t)cxx_eh3_word(p+8), cxx_eh3_word(p+12),
                           cxx_eh3_word(p+16)};
    return result->low >= -1 && result->high >= result->low &&
           result->catch_high > result->high && (uint32_t)result->catch_high < table->state_count &&
           result->catch_count && cxx_eh3_span(table,result->catch_map,result->catch_count,20);
}

static inline int cxx_eh3_catch_at(const cxx_eh3_table *table, const cxx_eh3_try *block,
                                   uint32_t index, cxx_eh3_catch *result)
{
    if (index >= block->catch_count) return 0;
    const uint8_t *p = table->image + block->catch_map + index*20;
    *result = (cxx_eh3_catch){cxx_eh3_word(p), cxx_eh3_word(p+4), cxx_eh3_word(p+12),
                             (int32_t)cxx_eh3_word(p+8), (int32_t)cxx_eh3_word(p+16)};
    return cxx_eh3_span(table,result->callback,1,1) &&
           (!result->type || cxx_eh3_span(table,result->type,1,17));
}

static inline int cxx_eh3_unwind_at(const cxx_eh3_table *table, int32_t state,
                                    int32_t *next, uint32_t *callback)
{
    if (state < 0 || (uint32_t)state >= table->state_count) return 0;
    const uint8_t *p = table->image + table->unwind_map + (uint32_t)state*8;
    *next = (int32_t)cxx_eh3_word(p);
    *callback = cxx_eh3_word(p+4);
    return *next >= -1 && *next < state &&
           (!*callback || cxx_eh3_span(table,*callback,1,1));
}

static inline int cxx_eh3_open(const uint8_t *image, uint32_t size, uint32_t rva,
                               cxx_eh3_table *result)
{
    cxx_eh3_table table = {.image=image,.size=size};
    if (!cxx_eh3_span(&table,rva,1,40)) return 0;
    const uint8_t *p = image+rva;
    if ((cxx_eh3_word(p)&0x1fffffffu) != 0x19930522u) return 0;
    table.state_count=cxx_eh3_word(p+4);
    table.unwind_map=cxx_eh3_word(p+8);
    table.try_count=cxx_eh3_word(p+12);
    table.try_map=cxx_eh3_word(p+16);
    table.ip_count=cxx_eh3_word(p+20);
    table.ip_map=cxx_eh3_word(p+24);
    table.unwind_help=(int32_t)cxx_eh3_word(p+28);
    table.flags=cxx_eh3_word(p+36);
    if (!cxx_eh3_span(&table,table.unwind_map,table.state_count,8) ||
        !cxx_eh3_span(&table,table.try_map,table.try_count,20) ||
        !cxx_eh3_span(&table,table.ip_map,table.ip_count,8)) return 0;
    uint32_t previous=0;
    for (uint32_t i=0;i<table.ip_count;++i) {
        const uint8_t *row=image+table.ip_map+i*8;
        uint32_t ip=cxx_eh3_word(row);
        int32_t state=(int32_t)cxx_eh3_word(row+4);
        if (ip<=previous || ip>=size || state < -1 ||
            (state>=0 && (uint32_t)state>=table.state_count)) return 0;
        previous=ip;
    }
    *result=table;
    return 1;
}

static inline int32_t cxx_eh3_state_at(const cxx_eh3_table *table, uint32_t pc)
{
    uint32_t first=0,limit=table->ip_count;
    while (first<limit) {
        uint32_t middle=first+(limit-first)/2;
        if (cxx_eh3_word(table->image+table->ip_map+middle*8)<=pc) first=middle+1;
        else limit=middle;
    }
    return first ? (int32_t)cxx_eh3_word(table->image+table->ip_map+(first-1)*8+4) : -1;
}

#endif
