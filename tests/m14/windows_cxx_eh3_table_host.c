/* Exercise the runtime parser directly against a mapped compiler fixture. */
#include "../../user/windows8/cxx-eh3-type.h"

__declspec(dllexport)
int inspect_eh3(const uint8_t *image, uint32_t size, uint32_t rva, uint32_t *observed)
{
    cxx_eh3_table table;
    if (!cxx_eh3_open(image,size,rva,&table)) return 0;
    observed[0] = table.try_count;
    observed[1] = 0;
    observed[2] = 0;
    for (uint32_t i=0;i<table.try_count;++i) {
        cxx_eh3_try block;
        if (!cxx_eh3_try_at(&table,i,&block)) return 0;
        for (uint32_t j=0;j<block.catch_count;++j) {
            cxx_eh3_catch entry;
            if (!cxx_eh3_catch_at(&table,&block,j,&entry)) return 0;
            ++observed[1];
        }
    }
    for (uint32_t i=0;i<table.state_count;++i) {
        int32_t next;
        uint32_t action;
        if (!cxx_eh3_unwind_at(&table,(int32_t)i,&next,&action)) return 0;
        if (action) ++observed[2];
    }
    for (uint32_t i=0;i<table.ip_count;++i) {
        const uint8_t *entry = image+table.ip_map+i*8;
        uint32_t ip = cxx_eh3_word(entry);
        int32_t previous = i ? (int32_t)cxx_eh3_word(entry-4) : -1;
        if (cxx_eh3_state_at(&table,ip)!=(int32_t)cxx_eh3_word(entry+4) ||
            cxx_eh3_state_at(&table,ip-1)!=previous) return 0;
    }
    return 1;
}

__declspec(dllexport)
int match_eh3(const uint8_t *image, const uint8_t *catch_image, uint32_t size,
              uint32_t throw_rva, uint32_t catch_rva, uint32_t adjectives,
              int32_t *observed)
{
    cxx_eh3_table thrown_table={.image=image,.size=size};
    cxx_eh3_table catch_table={.image=catch_image,.size=size};
    cxx_eh3_throw thrown;
    if (!cxx_eh3_throw_at(&thrown_table,throw_rva,&thrown)) return -1;
    cxx_eh3_type type;
    cxx_eh3_catch handler={.type=catch_rva,.adjectives=adjectives};
    int status=cxx_eh3_match(&thrown_table,&thrown,&catch_table,&handler,&type);
    if (status==1) {
        observed[0]=type.member;
        observed[1]=type.virtual_table;
        observed[2]=(int32_t)type.size;
    }
    return status;
}
