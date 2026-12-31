#ifndef ENGINE_WINDOWS8_H
#define ENGINE_WINDOWS8_H
#include <stdint.h>
#include <stddef.h>
#include <engine/wincontext142.h>
#include <engine/winprocess148.h>
#define W8_BASE UINT64_C(0x100000000)
/* Keep the runtime in its own 2 MiB page-table span, below the mailbox. */
#define W8_RUNTIME_LIMIT (W8_BASE+UINT64_C(0x200000))
#define W8_UPPER_PD_BASE UINT64_C(0x140000000)
#ifdef ENGINE_M14
/* Keep the PE32+ default executable base clear of automatic VM allocations. */
#define W8_FIXED_HIGH_PE_BASE W8_UPPER_PD_BASE
#define W8_FIXED_HIGH_PE_LIMIT UINT64_C(0x148000000)
#define W8_LARGE_VM_BASE1411 W8_FIXED_HIGH_PE_LIMIT
#else
#define W8_LARGE_VM_BASE1411 W8_UPPER_PD_BASE
#endif
#ifdef ENGINE_M14
#define W8_LIMIT UINT64_C(0x200000000)
#define W8_LARGE_VM_MAX1411 (W8_LIMIT-W8_LARGE_VM_BASE1411)
#else
#define W8_LIMIT UINT64_C(0x160000000)
#define W8_LARGE_VM_MAX1411 (384u*1024u*1024u)
#endif
/* Below 4 GiB and above the kernel's page allocator ceiling. */
#define W8_X86_BASE UINT64_C(0x40000000)
#define W8_X86_LIMIT UINT64_C(0x60000000)
#define W8_FIXED_PE_BASE1412 UINT64_C(0x400000)
/* Within one 2 MiB page-table span, reserved by the installed linker script. */
#define W8_FIXED_PE_LIMIT1412 UINT64_C(0x580000)
static inline unsigned w8_fixed_pe_range1412(uint64_t base,uint64_t bytes){
 return base>=W8_FIXED_PE_BASE1412&&base<W8_FIXED_PE_LIMIT1412&&bytes<=W8_FIXED_PE_LIMIT1412-base;
}
static inline unsigned w8_user_range1410(unsigned compat_x86,uint64_t base,uint64_t bytes){
#if defined(ENGINE_M14) && !defined(ENGINE_SETUP_MEDIA75)
 if(!compat_x86&&w8_fixed_pe_range1412(base,bytes))return 1;
#endif
 uint64_t low=compat_x86?W8_X86_BASE:W8_BASE;
 uint64_t high=compat_x86?W8_X86_LIMIT:W8_LIMIT;
 return base>=low&&base<high&&bytes<=high-base;
}
#define W8_MAILBOX UINT64_C(0x100800000)
_Static_assert(W8_RUNTIME_LIMIT<=W8_MAILBOX,"Windows runtime cannot overlap the mailbox");
#define W8_ENVIRONMENT143 UINT64_C(0x100900000)
#define W8_ENVIRONMENT_LIMIT143 16384u
#define W8_CLOCK_QUANTUM_MS 10u
#define W8_STACK_LOW UINT64_C(0x10a000000)
#define W8_STACK_TOP UINT64_C(0x10a800000)
#define W8_TEB UINT64_C(0x100a00000)
#define W8_PEB UINT64_C(0x100910000)
#define W8_THREAD_DUP_TAG1411 UINT64_C(0x1744000000000000)
#define W8_HEAP UINT64_C(0x120000000)
#define W8_PE_ARENA_BASE UINT64_C(0x110000000)
#define W8_PE_ARENA_BYTES (W8_HEAP-W8_PE_ARENA_BASE)
#define W8_PE_IMAGE_MAX (W8_PE_ARENA_BYTES-UINT64_C(65536))
#define W8_MAGIC 0x38574f53u
#define W8_IO 4096u
#ifdef ENGINE_M14
#define W8_DETACHED_PROCESS36 0x00000008u
#define W8_CREATE_FLAGS147 (0x0c000424u|W8_DETACHED_PROCESS36)
#else
#define W8_CREATE_FLAGS147 0x424u
#endif
#define W8_TEXT 16384u
/* Dependency reports use the same validated component specification. */
enum {W8_DEPENDENCY_MISSING1412, W8_DEPENDENCY_VERIFIED1412, W8_DEPENDENCY_LIBRARY1412,W8_DEPENDENCY_CONFLICT1412,W8_DEPENDENCY_GRAPH_REVIEW1412};
#define W8_FRAMEWORK_CHAIN_APP1412 "EngacerMsixChainApp"
#define W8_FRAMEWORK_GRAPH_LIMIT1412 16
typedef struct {
 char source_leaf[64],code[39];
 uint8_t digest[32];
 uint64_t install_bytes;
} w8_framework_choice1412;
typedef struct {
 uint32_t count;
 uint8_t source_digest[32],graph_digest[32];
 uint64_t source_install_bytes;
 w8_framework_choice1412 choices[W8_FRAMEWORK_GRAPH_LIMIT1412];
} w8_framework_review1412;
#define W8_INFO_INSTALL_GENERATION1412 6u
#define W8_INFO_CONSOLE_SCANOUT1413 7u
#define W8_INFO_SYSTEM_TIMES147 8u
#define W8_INFO_AFFINITY36 9u
#define W8_INFO_PROCESSOR36 10u
#define W8_INFO_VOLUME36 11u
#define W8_INFO_PERFORMANCE36 13u
#define W8_INFO_APPX36 12u
#define W8_BOOTSTRAP_ARGS1412 "EngacerBootstrapMSI"
#define W8_BOOTSTRAP_RECORD1412 "/.Engacer/BootstrapMsi.bin"
#define W8_DEPENDENCY_RECORD1412 "/.Engacer/DependencyRequest.bin"
#define W8_MSIEXEC1412 "/System/Windows/Installer/msiexec.exe"
#define W8_MAINTAIN_STAGE1410 "/.EngacerMSI/maintenance"
enum {W8_PREVIEW=1,W8_INSTALL,W8_RUN,W8_REMOVE,W8_INSPECT,W8_REPAIR1410,W8_UPDATE1410};
#define W8_PATCH_APPLY_ARGUMENT1412 "apply-reviewed-msp"
enum {W8_PROFILE_LEGACY147=1,W8_PROFILE_GENERIC147=2,W8_PROFILE_EXE148=4,W8_PROFILE_MSP1412=8,W8_PROFILE_APPX1412=16,W8_PROFILE_SETUP1412=32,W8_PROFILE_FRAMEWORK1412=64};
enum {W8_SYS_MAP=0x800,W8_SYS_UNMAP,W8_SYS_PROTECT,W8_SYS_OPEN,W8_SYS_READ,
 W8_SYS_WRITE,W8_SYS_SEEK,W8_SYS_CLOSE,W8_SYS_STAT,W8_SYS_ENUM,W8_SYS_MKDIR,
 W8_SYS_DELETE,W8_SYS_MOVE,W8_SYS_OUTPUT,W8_SYS_EXIT,W8_SYS_TIME,W8_SYS_YIELD,
 W8_SYS_METADATA,W8_SYS_INFO,W8_SYS_TRUNCATE,W8_SYS_RESERVE,W8_SYS_VMINFO,
 W8_SYS_THREAD_CREATE,W8_SYS_THREAD_EXIT,W8_SYS_THREAD_RESUME,
 W8_SYS_THREAD_STATUS,W8_SYS_SLEEP,W8_SYS_PARK,W8_SYS_WAKE,W8_SYS_THREAD_CLOSE,W8_SYS_QUIESCE,W8_SYS_THREAD_LIST,W8_SYS_ACCESS,W8_SYS_THREAD_BEGIN_EXIT,W8_SYS_PROCESS_CREATE,W8_SYS_PROCESS_STATUS,
 W8_SYS_PROCESS_CLOSE,W8_SYS_PROCESS_ID,W8_SYS_THREAD_ID,W8_SYS_PROCESS_TERMINATE,W8_SYS_EXCEPTION_REGISTER,W8_SYS_EXCEPTION_RETURN,W8_SYS_PROCESS_EPOCH,W8_SYS_SYNC_CREATE,W8_SYS_SYNC_OPERATION,W8_SYS_SYNC_CLOSE,W8_SYS_WAIT_OBJECTS,W8_SYS_PATH143,W8_SYS_FILE_OPEN143,W8_SYS_FILE_OP143,W8_SYS_REGISTRY143,W8_SYS_TEXT143,W8_SYS_UI144,W8_SYS_PAGE145,W8_SYS_MAPPING146,W8_SYS_PIPE147,W8_SYS_ALIAS147,W8_SYS_STREAM147,W8_SYS_PROCESSES148,W8_SYS_SECURITY148,W8_SYS_SOFTWARE148,W8_SYS_EXE148,W8_SYS_MAINTAIN1410,W8_SYS_STACK_GUARANTEE1411,W8_SYS_VM_QUERY1411,W8_SYS_WRITE_WATCH1411,W8_SYS_VM_LOCK1411,W8_SYS_DEPENDENCY1412,W8_SYS_AUDIO1413,W8_SYS_PRINT1413,W8_SYS_WHP1413,W8_SYS_GPU1413,W8_SYS_RAWINPUT1413,
 W8_SYS_USB_INTERFACE1413,W8_SYS_WDM_SPIN1413,W8_SYS_WDM_MDL1413,W8_SYS_LOOP_STREAM147,W8_SYS_VM_REJECTED,W8_SYS_OFFER18,W8_SYS_MSI_CHILD19,W8_SYS_MSI_OUTPUT19,W8_SYS_PE32_INSPECT20,W8_SYS_UART36};
/* A selected deferred Binary action, not an elevation request. The
 * argument address is only valid for the duration of the first offer. */
typedef struct {
 char name[73],binary[73],product[96],version[32],publisher[96];
 unsigned sequence,argument_bytes,writable_code;
} w8_action36;
typedef struct {
 char code[39];uint8_t package[32];unsigned bytes;
 w8_action36 action;
 uint64_t arguments;
} w8_offer18;
unsigned w8_stage_state18(unsigned,const char*);
unsigned w8_stage18(unsigned,const char*,const char*);
unsigned w8_stage_mixed36(unsigned,const char*);
unsigned w8_execute36(unsigned,const char*,const char*);
unsigned w8_drop18(unsigned);
void w8_recover18(void);
void w8_watch18(unsigned,uint64_t);
unsigned w8_leave18(uint64_t,unsigned);
enum {LOOP_NEW147,LOOP_CLOSE147,LOOP_BIND147,LOOP_LISTEN147,LOOP_CONNECT147,
      LOOP_ACCEPT147,LOOP_SEND147,LOOP_READ147,LOOP_LOCAL147,LOOP_PEER147,LOOP_ADDRESS147,LOOP_DNS147,LOOP_ANSWER147,LOOP_CANCEL_CONNECT147,
      LOOP_READY36,LOOP_SHUTDOWN36,LOOP_AVAILABLE36};
#define W8_PROCESS_CRITICAL_REGION1413 27u
#define W8_PROCESS_ACTIVE_CONSOLE1413 28u
#define W8_PROCESS_PRIORITY_BOOST 29u
#define W8_PROCESS_REPORT_FLAGS 30u
#define W8_PROCESS_SERVICE_NAME147 31u
#define W8_PROCESS_MACHINE36 32u
#define W8_PROCESS_RESTART_SET36 38u
#define W8_PROCESS_RESTART_GET36 39u
#define W8_PROCESS_RESTART_CLEAR36 40u
#define W8_PROCESS_QUERY_SELF36 37u
#define W8_PROCESS_CONSOLE36 36u
#define W8_PROCESS_CLASS36 35u
#define W8_PROCESS_CYCLES36 34u
#define W8_PROCESS_DUPLICATE36 33u
enum { W8_SPIN_INITIALIZE1413,W8_SPIN_ACQUIRE1413,W8_SPIN_RELEASE1413,W8_SPIN_LEVEL1413,
       W8_FAST_MUTEX_ENTER1413,W8_FAST_MUTEX_LEAVE1413,
       W8_SPIN_SHARED_ACQUIRE1413,W8_SPIN_SHARED_RELEASE1413,
       W8_SPIN_EXCLUSIVE_ACQUIRE1413,W8_SPIN_EXCLUSIVE_RELEASE1413 };
enum { W8_MDL_PIN1413,W8_MDL_UNPIN1413,W8_MDL_MAP1413,W8_MDL_UNMAP1413 };
#define W8_MDL_MAX_BYTES1413 (1024u*1024u)
enum {W8_PRINT_OPEN1413=1,W8_PRINT_CLOSE1413,W8_PRINT_START1413,W8_PRINT_WRITE1413,
 W8_PRINT_END1413,W8_PRINT_RESULT1413,W8_PRINT_ABORT1413,W8_PRINT_QUERY1413,W8_PRINT_DELETE1413,W8_PRINT_METADATA1413};
typedef struct {uint16_t title[128];char queue[1024];} w8_print_metadata1413;
/* Current Windows clients use a restricted interactive native-owner profile.
 * Product-scoped installation review is separate from administrator membership. */
#define W8_SECURITY_AUTHENTICATED148 1u
#define W8_SECURITY_USERS148 2u
#define W8_SECURITY_INTERACTIVE148 4u
#define W8_SECURITY_ADMINISTRATORS36 8u
static inline unsigned w8_builtin_member36(unsigned groups,unsigned rid){
 unsigned bit=rid==544?W8_SECURITY_ADMINISTRATORS36:rid==545?W8_SECURITY_USERS148:0;
 return (groups&bit)!=0;
}
#define W8_PROFILE_SID_BYTES1411 28u
#define W8_WAIT_PROCESS32 UINT64_C(0x100000000) /* Internal wait list only. */
#define W8_PROCESS_TAG UINT64_C(0x80000000)
#define W8_HANDLE_TAG_MASK UINT64_C(0xffffffffe0000000)
typedef struct {char source[256],command[1200],directory[256];uint32_t flags;uint64_t environment;uint32_t environment_bytes,error_mode148;uint32_t inherit147,startup_flags147;uint64_t std_handles147[3];} w8_process_request;
typedef struct {uint32_t type,state,accepted,exit_code,service_exit,checkpoint,wait_hint;} w8_service_status1411;
typedef struct {uint64_t process,thread;uint32_t process_id,thread_id;} w8_process_result;
enum { W8_SYNC_TIMER_REPLACE1413=8,W8_SYNC_TIMER_CANCEL1413,W8_SYNC_TIMER_REPLACE_DEFERRED1413 };
typedef struct {uint32_t kind,manual;int32_t count,maximum;uint32_t access;uint16_t name[96];} w8_sync_request142;
typedef struct {uint64_t handle;uint32_t existed,pad;} w8_sync_result142;
typedef struct {uint64_t source,destination,bytes,transferred;} w8_process_read1411;
typedef struct {
 uint64_t base,allocation;
 uint32_t allocation_protect,padding;
 uint64_t bytes;
 uint32_t state,protect,type,reserved;
} w8_memory_basic1411;
_Static_assert(sizeof(w8_memory_basic1411)==48,"Windows AMD64 memory information ABI");
typedef struct {uint64_t handles[32];uint32_t count,all,timeout,pad;} w8_wait_request142;

typedef struct {char native[256];uint16_t windows[512];} w8_path_result143;
#define W8_FILE_EXECUTE1411 32u
typedef struct {char path[256];uint32_t access,share,creation,flags;} w8_file_request143;
typedef struct {uint64_t offset,length;uint32_t flags,reserved;} w8_file_lock_request143;
#define W8_FILE_COPY148 24u
#define W8_FILE_WRITE148 25u
#define W8_FILE_READ_AT1411 26u
#define W8_FILE_WRITE_AT1411 27u
#define W8_FILE_GET_INHERIT1411 28u
#define W8_FILE_SET_INHERIT1411 29u
#define W8_FILE_CONTROL1413 30u
#define W8_FILE_APPEND1413 31u
#define W8_FILE_QUERY_MODE1413 32u
#define W8_FILE_GET_TIMES 33u
#define W8_FILE_HANDLE_INFO36 34u
#define W8_FILE_DUPLICATE36 35u
#define W8_FILE_QUERY_DACL36 36u
#define W8_FILE_SET_DACL36 37u
#define W8_FILE_FINAL_PATH36 38u
#define W8_FILE_STANDARD36 39u
#define W8_FILE_RESIZE36 40u
#define W8_FILE_REOPEN36 41u
#define W8_FILE_NT_READ36 42u
#define W8_FILE_REPLACE36 44u
#define W8_FILE_NT_WRITE36 43u
#define W8_FILE_READ_CONTROL36 64u
#define W8_FILE_WRITE_DAC36 128u
#define W8_FILE_OPEN_OVERLAPPED1413 UINT32_C(0x40000000)
typedef struct {
 uint64_t input,output,overlapped;
 uint32_t code,input_bytes,output_bytes,reserved;
} w8_file_control1413;
#define W8_FILE_OPEN_INHERIT1411 UINT32_C(0x80000000)
#define W8_FILE_TAG143 UINT64_C(0x10000000)
#define W8_REGISTRY_TAG143 UINT64_C(0xa0000000)
typedef struct {uint64_t root,name,data,result;uint32_t access,flags,bytes,type,index,name_capacity;uint64_t name_output;} w8_registry_request143;
typedef struct {uint64_t handle,time;uint32_t type,bytes,name_units,disposition;} w8_registry_result143;
typedef struct {uint32_t subkeys,max_subkey_units,max_class_units,values,max_value_name_units,max_value_bytes;} w8_registry_info148;
typedef struct {uint64_t teb;uint32_t id,state;} w8_thread_snapshot;
typedef struct {uint64_t size,time[3];uint32_t attributes,crc,kind;char name[256];uint64_t identity;} w8_file_info;
typedef struct {
 char component[96];
 uint32_t machine,version[4],error;
} w8_dependency_request1412;
/* A normal PE import names a module, not a four-part file version.
   Reserve an out-of-range major number without changing saved record layout. */
#define W8_IMPORT_MAJOR13 UINT32_MAX
static inline unsigned w8_direct_import13(const w8_dependency_request1412 *r){
 return r->machine==0x8664&&r->version[0]==W8_IMPORT_MAJOR13&&
        !r->version[1]&&!r->version[2]&&!r->version[3];
}
typedef struct {
 uint32_t magic,command,status,percent;
 char source[256],product_root[256],user_root[256],windows_root[256];
 union {
  char arguments[1024];
  struct {
   /* Assisted MSI installs supply an empty command line and a checked request. */
   char empty_arguments1412[1024-sizeof(w8_dependency_request1412)];
   w8_dependency_request1412 dependency_requirement1412;
  };
 };
 char product[96],version[32],publisher[96],code[40];
 uint32_t files,registry,shortcuts,features;
 uint64_t total_bytes;
 char message[192];
 char startup_command[1200],startup_directory[256];
 uint32_t process_id,startup_flags;
 uint64_t environment;uint32_t environment_bytes,reserved143;
 uint64_t std_handles147[3];uint32_t startup_flags147,reserved147;
 uint8_t source_sha147[32];uint32_t profile147,error_mode148;
} w8_mailbox;
_Static_assert(sizeof(w8_mailbox)<=4096,"Windows startup mailbox must fit its checked page");
#ifndef W8_USER
#include <engine/process.h>
typedef struct {unsigned state,command,status,percent,revision;uint64_t peak_pages,quanta;
 char product[96],version[32],publisher[96],code[40],message[192],output[W8_TEXT];
 unsigned files;uint64_t total_bytes;
 uint8_t source_sha147[32];uint32_t profile147,job_id147,registry147,shortcuts147,features147;uint64_t reserved_review147;
#ifdef ENGINE_M14
 w8_dependency_request1412 dependency1412;
 char dependency_app1412[39],dependency_owner1412[65];
 uint64_t dependency_generation1412;
 uint64_t dependency_reserved1412;
#endif
} w8_info;
extern volatile unsigned w8_active;
unsigned w8_start(unsigned,const char*,const char*,const char*,const char*);
#ifdef ENGINE_M14
typedef struct {
 char root[256],user[256];
 uint64_t generation;
 unsigned directory_present,command,bootstrap;
 uint8_t source_digest[32],bootstrap_digest[32];
 char setup_id[33];
 w8_dependency_request1412 requirement;
} w8_install_target1412;
typedef struct {
 uint64_t generation, source_bytes;
 uint8_t digest[32];
 char source[256], owner[65];
 uint32_t property_bytes, property_count;
 char properties[512];
} w8_bootstrap_msi1412;
unsigned w8_has_framework_review1412(unsigned);
unsigned w8_pending_framework_app1412(const char*);
void w8_recover_framework_chains1412(void);
unsigned w8_start_framework_chain1412(unsigned,const char*,const char*,const uint8_t[32],
                                      const w8_install_target1412*);
unsigned w8_start_framework_app1412(unsigned,const char*,const char*,const char*,const uint8_t[32]);
unsigned w8_capture_setup_update1412(const char*,const char*,const char*,w8_install_target1412*);
unsigned w8_start_standalone_setup1412(const char*,const uint8_t[32],const char*,const char*);
unsigned w8_start_setup1412(const char*,const uint8_t[32],const w8_install_target1412*);
unsigned w8_start_bootstrap_review1412(const char*,const char*,w8_install_target1412*,char[256]);
unsigned w8_start_bootstrap_install1412(const char*,const uint8_t[32],const w8_install_target1412*);
unsigned w8_saved_bootstrap1412(const char*,const char*,w8_bootstrap_msi1412*);
unsigned w8_saved_dependency1412(const char*,const char*,w8_dependency_request1412*);
unsigned w8_start_patch_check1412(const char*,const char*,const char*,w8_install_target1412*);
unsigned w8_start_patch_apply1412(const char*,const w8_install_target1412*);
unsigned w8_capture_install_target1412(unsigned,const char*,const char*,w8_install_target1412*);
unsigned w8_start_component1412(const char*,const char*,const char*,const uint8_t[32],const w8_install_target1412*);
unsigned w8_start_maintenance1412(unsigned,const char*,const char*,const char*,
                                 const uint8_t[32],const w8_install_target1412*);
#endif
unsigned w8_repair_published_setup1412(const char*,const char*,const char*);
unsigned w8_published_setup_path1412(const char*,const char*,const char*);
unsigned w8_start_app_args147(const char*,const char*,const char*,const char*,const char*);
unsigned w8_start_app1410(const char*,const char*,const char*,const char*);
unsigned w8_start_reviewed147(unsigned,const char*,const char*,const char*,const char*,const uint8_t[32]);
unsigned w8_pending(void);
#if defined(ENGINE_M14) && !defined(W8_USER)
typedef void (*w8_kernel_apc_fn1413)(uintptr_t context);
/* Native scheduler CPU only. Callbacks run at the ready-thread boundary,
   with interrupts disabled. Callbacks must not block or enter user code. */
int w8_queue_kernel_apc1413(uint32_t process_id,uint64_t thread_id,
                           w8_kernel_apc_fn1413 callback,uintptr_t context,unsigned special);
#endif
unsigned w8_tasks_alive(void);
unsigned w8_shutdown_services147(void);
void w8_session_services162(const char *user);
unsigned w8_runnable(void);
void w8_pump(void);
void w8_cancel(void);
const w8_info *w8_current(void);
unsigned w8_parallel_apps(void);
void w8_next_task(void);
void w8_cancel_task(void);
trap_frame *w8_trap(trap_frame*);
unsigned w8_install_runtime(void*);
#endif
#endif
