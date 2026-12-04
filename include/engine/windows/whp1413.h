#ifndef ENGINE_WINDOWS_WHP1413_H
#define ENGINE_WINDOWS_WHP1413_H

#include <stdint.h>

enum {
    W8_WHP_CREATE1413,
    W8_WHP_SET_PROPERTY1413,
    W8_WHP_SETUP1413,
    W8_WHP_DELETE1413,
    W8_WHP_CREATE_VP1413,
    W8_WHP_DELETE_VP1413,
    W8_WHP_GET_REGS1413,
    W8_WHP_SET_REGS1413,
    W8_WHP_MAP_GPA1413,
    W8_WHP_UNMAP_GPA1413,
    W8_WHP_RUN_VP1413,
    W8_WHP_CANCEL_VP1413
};

enum { WHP1413_PROCESSOR_COUNT=0x1fff, WHP1413_RAX=0, WHP1413_RIP=0x10,
       WHP1413_RFLAGS=0x11, WHP1413_CS=0x13, WHP1413_CR0=0x1c,
       WHP1413_CR3=0x1e, WHP1413_CR4=0x1f, WHP1413_EFER=0x2001,
       WHP1413_REG_LIMIT=8, WHP1413_CONTINUE=1 };

typedef struct { uint64_t source,flags; } whp1413_gpa_map;
typedef struct { uint64_t names,values; } whp1413_register_io;
typedef struct { uint64_t low,high; } whp1413_register_value;
typedef struct { uint64_t base; uint32_t limit; uint16_t selector,attributes; } whp1413_segment;
typedef struct {
    uint8_t instruction_count, reserved[3], instruction[16];
    uint32_t access;
    uint16_t port, reserved_words[3];
    uint64_t rax,rcx,rsi,rdi;
    whp1413_segment ds,es;
} whp1413_io_port;
_Static_assert(sizeof(whp1413_io_port)==96,"WinHvPlatform x64 port I/O context size");

typedef struct {
    uint32_t reason,reserved;
    uint16_t execution_state;
    uint8_t instruction_length,reserved_byte;
    uint32_t reserved_word;
    uint64_t cs_base;
    uint32_t cs_limit;
    uint16_t cs_selector,cs_attributes;
    uint64_t rip,rflags;
    union {
        struct {
            uint8_t instruction_count, instruction_reserved[3],instruction[16];
            uint32_t memory_access;
            uint64_t gpa,gva;
        };
        whp1413_io_port io_port;
        uint8_t reserved_exit_data[176];
    };
} whp1413_exit_context;
_Static_assert(sizeof(whp1413_exit_context)==224,"WinHvPlatform x64 exit context size");

#endif
