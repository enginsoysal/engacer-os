#ifndef W8_RUNTIME_H
#define W8_RUNTIME_H
#define W8_USER
#include <engine/windows8.h>
#include <stdint.h>
#include <stddef.h>
#define MS __attribute__((ms_abi))
#define NORETURN __attribute__((noreturn))
typedef uint16_t WCHAR;
typedef uint64_t HANDLE;
typedef struct {uint32_t lo,hi;} FILETIME;
extern w8_mailbox *const job8;
uint64_t sys8(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
int hardware_random8(void *out,unsigned bytes);
NORETURN void fail8(const char*);
NORETURN void exit8(unsigned);
void print8(const char*);
void number8(uint64_t);
unsigned len8(const char*);
unsigned wlen8(const WCHAR*);
int equal8(const char*,const char*);
int case8(const char*,const char*);
void copy8(char*,const char*,unsigned);
void append8(char*,const char*,unsigned);
typedef struct {uint32_t owner,depth;} lock142;
uint64_t teb142(void);
unsigned tid142(void);
#ifdef ENGINE_M14
HANDLE driver_worker_start1413(unsigned (MS *entry)(void *),void *context);
void driver_worker_join1413(HANDLE worker);
int32_t MS driver_etw_register1413(const void *,const void *,void *,uint64_t *);
int32_t MS driver_etw_unregister1413(uint64_t);
int32_t MS driver_etw_write_transfer1413(uint64_t,const void *,const void *,const void *,unsigned,const void *);
int32_t MS driver_etw_write1413(uint64_t,const void *,const void *,unsigned,const void *);
int32_t MS driver_etw_information1413(uint64_t,unsigned,const void *,unsigned);
void driver_etw_close1413(void);
#endif
size_t global_resize36(void *pointer,size_t requested);
int process_heap_lock36(int acquire);
void lock_enter142(lock142*);
void lock_leave142(lock142*);
void *alloc8(size_t);
size_t largest_free_heap1411(void);
typedef struct {
 uintptr_t data;
 uint32_t bytes;
 uint8_t overhead,region;
 uint16_t flags;
 uint64_t details[3];
} heap_walk_entry1411;
_Static_assert(sizeof(heap_walk_entry1411)==40,"AMD64 PROCESS_HEAP_ENTRY ABI");
unsigned process_heap_walk1411(heap_walk_entry1411 *);
void free8(void*);
size_t allocation_size8(const void*);
size_t process_heap_available8(void);
unsigned validate_process_heap1411(const void*);
void enable_heap_termination1411(void);
unsigned heap_termination_enabled1411(void);
NORETURN void heap_corruption1411(void);
void *realloc8(void*,size_t);
void *calloc8(size_t,size_t);
void *memcpy(void*,const void*,size_t);
void *memset(void*,int,size_t);
void *memmove(void*,const void*,size_t);
int memcmp(const void*,const void*,size_t);
size_t strlen(const char*);
int utf8_to16(const char*,WCHAR*,unsigned);
int utf16_to8(const WCHAR*,char*,unsigned);
int open8(const char*,unsigned);
int read8(int,void*,unsigned);
int write8(int,const void*,unsigned);
int64_t seek8(int,int64_t,unsigned);
int close8(int);
int stat8(const char*,w8_file_info*);
unsigned load8(const char*,void**,unsigned);
int save8(const char*,const void*,unsigned);
int mkdir8(const char*);
int remove8(const char*);
void progress8(unsigned,const char*);
void init_win8(void);
void *static_refusal8(const char*,const char*,unsigned);
void *resolve8(const char*,const char*,unsigned);
uint64_t pe8_load(const char*,unsigned*);
uint64_t pe8_load_search1411(const char*,unsigned*,unsigned);
uint64_t pe8_named(const char*,unsigned*,unsigned);
uint64_t pe8_add_directory1411(const char*);
void pe8_set_default_search1412(unsigned);
unsigned pe8_set_directory36(const char *);
unsigned pe8_remove_directory1411(uint64_t);
void *pe8_symbol(uint64_t,const char*,unsigned);
void *pe8_import(const char*,const char*,unsigned);
void pe8_inspect(const char*);
uint64_t pe8_find_resource(uint64_t,const WCHAR*,const WCHAR*,unsigned,unsigned,unsigned*);
unsigned pe8_resource_data(uint64_t,uint64_t,const void**,unsigned*);
uint64_t pe8_module(const char*);
unsigned pe8_module_handle1411(const char*,uint64_t,unsigned,int,uint64_t*);
unsigned pe8_export_name36(uint64_t,uint64_t *,uint64_t *,char *,unsigned,unsigned *);
const char *pe8_path(uint64_t);
unsigned pe8_snapshot36(uint64_t *,unsigned);
uint64_t pe8_main(void);
#ifdef ENGINE_M14
#define SYSTEM_NT_PATH36 "/System/Windows/System32/ntdll.dll"
#define SYSTEM_NT_WIN36 "C:\\Windows\\System32\\ntdll.dll"
#define SYSTEM_K32_PATH36 "/System/Windows/System32/kernel32.dll"
#define SYSTEM_K32_WIN36 "C:\\Windows\\System32\\kernel32.dll"
#define SYSTEM_WS_PATH36 "/System/Windows/System32/wsock32.dll"
#define SYSTEM_WS2_PATH36 "/System/Windows/System32/ws2_32.dll"
#define SYSTEM_WS2_WIN36 "C:\\Windows\\System32\\ws2_32.dll"
#define SYSTEM_WS_WIN36 "C:\\Windows\\System32\\wsock32.dll"
#define SYSTEM_RPC_PATH36 "/System/Windows/System32/rpcrt4.dll"
#define SYSTEM_RPC_WIN36 "C:\\Windows\\System32\\rpcrt4.dll"
uint64_t pe8_system36(unsigned provider);
#endif
int64_t pe8_protect145(uint64_t,uint64_t,unsigned,uint64_t);
int pe8_release(uint64_t);
int pe8_driver_cancel1413(unsigned);
#define W8_USB_FILE_TAG1413 (UINT64_C(1)<<62)
unsigned pe8_usb_publish1413(const char *,WCHAR *,unsigned);
unsigned pe8_usb_discovered_link1413(const char *,uint64_t,WCHAR *,unsigned);
int64_t pe8_usb_open1413(const WCHAR *,unsigned,unsigned,unsigned,unsigned);
int64_t pe8_usb_query_file1413(uint64_t);
int pe8_usb_close1413(uint64_t);
int32_t pe8_usb_control1413(uint64_t,uint32_t,void *,void *,uint32_t,uint32_t,uint32_t *,const void *);
unsigned pe8_usb_cancel1413(uint64_t,const void *);

int32_t pe8_driver_control1413(const char *,uint32_t,void *,void *,uint32_t,uint32_t,uint32_t *);
int64_t pe8_query_memory1411(uint64_t,uint64_t);
unsigned pe8_disable_thread_notifications(uint64_t);
unsigned pe8_empty_activation_context(uint64_t,unsigned);
void pe8_shutdown(void);
#ifdef ENGINE_M14
void fls_thread_exit147(void);
#endif
void pe8_thread_attach(void);
void pe8_thread_detach(void);
NORETURN void pe8_exit(unsigned);
void pe8_run(const char*,const char*);
unsigned pe8_exception_dispatch(w8_exception_record142*,w8_context142*);
unsigned pe8_software_dispatch148(w8_exception_record142*,w8_context142*);
NORETURN void pe8_rtl_unwind148(uint64_t,uint64_t,w8_exception_record142*,uint64_t,w8_context142*,uint64_t);
NORETURN void exception_resume148(w8_context142*);
int seh_c_specific142(w8_exception_record142*,uint64_t,w8_context142*,void*);
#ifdef ENGINE_M14
int seh_cpp3_148(w8_exception_record142*,uint64_t,w8_context142*,void*);
void MS pe8_cxx_prepare148(uint64_t,uint64_t,uint64_t[4]);
#endif
uint64_t pe8_virtual_unwind1411(unsigned,uint64_t,uint64_t,const void *,w8_context142 *,
                               uint64_t *,uint64_t *,void *);
const void *pe8_lookup_function1411(uint64_t,uint64_t *);
unsigned pe8_register_unwind1411(uint64_t,uint64_t,unsigned,
                                 const void *(MS *)(uint64_t,void *),void *);
unsigned pe8_delete_unwind1411(uint64_t);
unsigned pe8_add_unwind_table1411(const uint8_t*,unsigned,uint64_t);
unsigned pe8_register_grow36(uint64_t *,const uint8_t *,unsigned,unsigned,uint64_t,uint64_t);
void pe8_update_grow36(uint64_t,unsigned,unsigned);
void msi8_execute(void);
#ifdef ENGINE_M14
unsigned exe148_source(const char*);
void exe148_review(void);
void exe148_execute(void);
#endif
#endif
