#ifndef ENGACER_WINPROCESS148_H
#define ENGACER_WINPROCESS148_H
#include <stdint.h>
#ifdef ENGINE_M14
#define W8_PROCESS_SNAPSHOT_MAX148 7u
#else
#define W8_PROCESS_SNAPSHOT_MAX148 4u
#endif
typedef struct {uint32_t pid,parent,threads;char name[64];} w8_process_record148;
typedef struct {uint32_t count;w8_process_record148 records[W8_PROCESS_SNAPSHOT_MAX148];} w8_process_snapshot148;
_Static_assert(sizeof(w8_process_snapshot148)==4+76*W8_PROCESS_SNAPSHOT_MAX148,"Bounded process metadata snapshot ABI");
#endif
