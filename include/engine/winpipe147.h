#ifndef ENGINE_WINPIPE147_H
#define ENGINE_WINPIPE147_H
#include <stdint.h>
#define WPIPE_TAG147 UINT64_C(0x1049000000000000)
#define WPIPE_TAG_MASK147 UINT64_C(0xffff000000000000)
enum {WPIPE_CREATE147=1,WPIPE_READ147,WPIPE_WRITE147,WPIPE_CLOSE147,WPIPE_DUPLICATE147,WPIPE_QUERY147,WPIPE_FLAGS147,WPIPE_PEEK1411};
enum {WPIPE_NAMED_CREATE1411=9,WPIPE_NAMED_OPEN1411,WPIPE_NAMED_WAIT1411,
      WPIPE_NAMED_CONNECT1411,WPIPE_NAMED_DISCONNECT1411,WPIPE_NAMED_MODE1411,
      WPIPE_NAMED_MESSAGE_WRITE1411,WPIPE_NAMED_TRANSACTION_CHECK1411,WPIPE_NAMED_CANCEL1411,WPIPE_NAMED_SERVER_PID36};
typedef struct {char name[256];uint32_t access,inherit,mode,instances,first,overlapped;} wpipe_named1411;
typedef struct {uint64_t internal,high;uint32_t offset,offset_high;uint64_t event;} wpipe_overlapped1411;
typedef struct {uint32_t hint,inherit;uint64_t read,write;} wpipe_pair147;
typedef struct {uint64_t source,result;uint32_t inherit,flags,access,reserved;} wpipe_duplicate147;
#endif
