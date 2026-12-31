#ifndef ENGINE_VOLUME6_H
#define ENGINE_VOLUME6_H
#include <stdint.h>
#define V6_PAGE 4096u
#define V6_COMPONENT_BYTES36 63u
#ifdef ENGINE_M14
/* Fresh desktop volumes. Two 841-page metadata banks plus reserved space. */
#define V6_VERSION 3u
#define V6_ENTRIES 12288u
#define V6_DATA_START 1696u
#else
#define V6_VERSION 1u
#define V6_ENTRIES 1024u
#define V6_DATA_START 160u
#endif
#define V6_OK 0u
#define V6_IO 1u
#define V6_INVALID 2u
#define V6_NOTFOUND 3u
#define V6_EXISTS 4u
#define V6_FULL 5u
#define V6_RO 7u
#define V6_LIMIT 8u
#define V6_BUSY 9u
#define V6_ACCESS 10u
#define V6_DENY_READ 1u
#define V6_DENY_WRITE 2u
typedef struct {char path[256];uint64_t first,size;uint32_t crc,kind;} v6_entry;
typedef unsigned (*v6_transfer)(void*,uint64_t,void*,unsigned);
typedef unsigned (*v6_flush)(void*);
typedef unsigned (*v6_source)(void*,uint64_t,void*,unsigned);
typedef struct {
 void *context;v6_transfer read,write;v6_flush flush;uint64_t blocks,generation;
 unsigned active,mounted,readonly,previous_valid;
 v6_entry entries[V6_ENTRIES],previous[V6_ENTRIES],pending[V6_ENTRIES];
 union {uint8_t page[V6_PAGE];uint16_t order[V6_ENTRIES];};
#ifdef ENGINE_M14
 /* Indexed by physical bank, then catalog slot. No path sidecars. */
 uint8_t rights36[2][V6_ENTRIES/4];
#endif
} v6_volume;
#ifdef ENGINE_M14
/* Optional kernel policy, outside the durable format. A path preflights a direct
 * mutation; pending validates a complete candidate table; two NULLs mean format. */
typedef unsigned (*v6_guard148)(v6_volume*,const char*,const v6_entry*);
void v6_set_guard148(v6_guard148);
void v6_set_capacity_report(void (*report)(const char*));
#endif
unsigned v6_format(v6_volume*);
unsigned v6_mount(v6_volume*);
#ifdef ENGINE_M14
/* Trusted filesystem callers only. The caller must independently verify
 * ownership before changing an object's restrictions. */
unsigned v6_set_denied36(v6_volume*,const char*,unsigned);
unsigned v6_get_denied36(const v6_volume*,const char*,unsigned*);
/* Internal COW buffers only. No user-facing read or mapped access. */
unsigned v6_preserve_page36(v6_volume*,const char*,uint64_t,void*,unsigned,unsigned*);
unsigned v6_verify_update36(v6_volume*,const char*);
unsigned v6_import_staged(v6_volume*);
#define V6_GROUP 128u
typedef struct {char from[256],to[256];} v6_move;
unsigned v6_collect(v6_volume*);
unsigned v6_publish(v6_volume*);
void v6_discard(v6_volume*);
unsigned v6_move_files(v6_volume*,const v6_move*,unsigned);
#endif
unsigned v6_mkdir(v6_volume*,const char*);
#ifdef ENGINE_M14
/* Paths in order: destination, source, optional backup. The auxiliary
 * records follow the same order. Data and records share a catalog commit. */
typedef unsigned (*v6_transform36)(void*,const v6_entry*,char*,void*);
typedef struct v6_insert36 {
 const struct v6_insert36 *next;
 char path[256];
 const void*data;
 unsigned bytes;
} v6_insert36;
unsigned v6_insert_records36(v6_volume*,const v6_insert36*);
unsigned v6_rewrite_records36(v6_volume*,v6_transform36,void*,void*);
unsigned v6_replace36(v6_volume*,const char*const*,const char*const*,const void*,const void*,unsigned);
#endif
unsigned v6_put(v6_volume*,const char*,uint64_t,v6_source,void*);
unsigned v6_read(v6_volume*,const char*,uint64_t,void*,unsigned,unsigned*);
unsigned v6_remove(v6_volume*,const char*);
#ifdef ENGINE_M8
unsigned v6_rename(v6_volume*,const char*,const char*,unsigned);
#endif
unsigned v6_verify(v6_volume*,const char*);
#ifdef ENGINE_M11
unsigned v6_move_tree11(v6_volume*,const char*,const char*,unsigned);
unsigned v6_remove_tree11(v6_volume*,const char*);
#ifdef ENGINE_M14
unsigned v6_remove_trees1412(v6_volume*,const char *const*,unsigned);
#endif
#ifdef ENGINE_M14
unsigned v6_replace_tree1412(v6_volume*,const char*,const char*);
unsigned v6_remove_registry_key1412(v6_volume*,const char*);
unsigned v6_overlay_tree1410(v6_volume*,const char*,const char*);
unsigned v6_overlay_files1412(v6_volume*,const char*,const char*,const uint8_t[V6_ENTRIES/8]);
#endif
unsigned v6_stream_seal11(v6_volume*);
unsigned v6_stream_check11(v6_volume*,unsigned*);
unsigned v6_stream_finish_expected11(v6_volume*,uint64_t,uint32_t);
#endif
uint64_t v6_capacity(const v6_volume*);
uint64_t v6_used(const v6_volume*);
#ifdef ENGINE_M7
unsigned v6_stream_begin(v6_volume*,const char*,uint64_t);
unsigned v6_stream_append(v6_volume*,const void*,unsigned);
unsigned v6_stream_finish(v6_volume*);
void v6_stream_abort(v6_volume*);
#endif
#ifdef ENGINE_M74
unsigned v6_read_scratch(v6_volume*,const char*,uint64_t,void*,unsigned,unsigned*,void*);
#endif
#endif
