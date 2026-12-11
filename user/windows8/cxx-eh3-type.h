#ifndef ENGACER_CXX_EH3_TYPE_H
#define ENGACER_CXX_EH3_TYPE_H

#include "cxx-eh3-table.h"

typedef struct {
    uint32_t flags, destructor, type_array;
} cxx_eh3_throw;

typedef struct {
    uint32_t flags, descriptor, size, copy;
    int32_t member, virtual_table, virtual_index;
} cxx_eh3_type;

static inline int cxx_eh3_throw_at(const cxx_eh3_table *image, uint32_t rva,
                                  cxx_eh3_throw *result)
{
    if (!cxx_eh3_span(image,rva,1,16)) return 0;
    const uint8_t *p=image->image+rva;
    cxx_eh3_throw value={cxx_eh3_word(p),cxx_eh3_word(p+4),cxx_eh3_word(p+12)};
    if (!cxx_eh3_span(image,value.type_array,1,4) ||
        (value.destructor && !cxx_eh3_span(image,value.destructor,1,1))) return 0;
    uint32_t count=cxx_eh3_word(image->image+value.type_array);
    if (!count || !cxx_eh3_span(image,value.type_array+4,count,4)) return 0;
    *result=value;
    return 1;
}

static inline int cxx_eh3_type_at(const cxx_eh3_table *image, uint32_t rva,
                                 cxx_eh3_type *result)
{
    if (!cxx_eh3_span(image,rva,1,28)) return 0;
    const uint8_t *p=image->image+rva;
    cxx_eh3_type type={
        .flags=cxx_eh3_word(p),.descriptor=cxx_eh3_word(p+4),
        .member=(int32_t)cxx_eh3_word(p+8),.virtual_table=(int32_t)cxx_eh3_word(p+12),
        .virtual_index=(int32_t)cxx_eh3_word(p+16),.size=cxx_eh3_word(p+20),
        .copy=cxx_eh3_word(p+24)
    };
    if (!type.size || !cxx_eh3_span(image,type.descriptor,1,17) ||
        (type.copy && !cxx_eh3_span(image,type.copy,1,1))) return 0;
    *result=type;
    return 1;
}

/* Decorated names can refer to the same type in independently linked images. */
static inline int cxx_eh3_names_equal(const cxx_eh3_table *left, uint32_t left_rva,
                                     const cxx_eh3_table *right, uint32_t right_rva)
{
    if (!cxx_eh3_span(left,left_rva,1,17) || !cxx_eh3_span(right,right_rva,1,17))
        return -1;
    uint32_t a=left_rva+16,b=right_rva+16;
    int equal=1;
    while (a<left->size && b<right->size) {
        uint8_t x=left->image[a++],y=right->image[b++];
        if (x!=y) equal=0;
        if (!x || !y) return equal;
    }
    return -1;
}

/* Returns 1 for a match, 0 for a mismatch, and -1 for invalid metadata. */
static inline int cxx_eh3_match(const cxx_eh3_table *thrown_image,
                               const cxx_eh3_throw *thrown,
                               const cxx_eh3_table *catch_image,
                               const cxx_eh3_catch *handler,cxx_eh3_type *result)
{
    if (handler->type && (thrown->flags & 3u & ~handler->adjectives)) return 0;
    const uint8_t *types=thrown_image->image+thrown->type_array;
    uint32_t count=cxx_eh3_word(types);
    for (uint32_t i=0;i<count;++i) {
        cxx_eh3_type type;
        if (!cxx_eh3_type_at(thrown_image,cxx_eh3_word(types+4+i*4),&type)) return -1;
        if ((type.flags&2u) && !(handler->adjectives&8u) && handler->type) continue;
        int matches=handler->type?cxx_eh3_names_equal(thrown_image,type.descriptor,
                                                       catch_image,handler->type):1;
        if (matches<0) return -1;
        if (matches) {
            *result=type;
            return 1;
        }
    }
    return 0;
}

#endif
