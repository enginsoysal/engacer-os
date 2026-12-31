#include <engine/windows8.h>
#include <engine/install/m6.h>
#include <engine/elf.h>
#include <engine/m3.h>
#include <engine/sha256.h>
#ifdef ENGINE_M14
#include <engine/audio74.h>
#include <engine/ui/gpu1413.h>
#include <engine/printing/transport1413.h>
#include <engine/winproduct147.h>
#include <engine/wintxn147.h>
#include <engine/winexe148.h>
#include <engine/win-msi-command1412.h>
#include <engine/windows/usb_interface1413.h>
#define ENGINE_EXE_BROKER148 1
static unsigned installer_user_grant147(const char*,unsigned);
static unsigned exe_user_grant148(const char*,unsigned);
static unsigned exe_admit148(unsigned,const uint8_t*);
static unsigned hash_file8(const char*,uint64_t,uint8_t[32]);
static unsigned patch_source1412(const char*);
static unsigned exe_hash_file148(const char*,uint64_t,const char*);
#endif
extern void *memmove(void*,const void*,size_t);
#define NX (UINT64_C(1)<<63)
#define RESERVED141 UINT64_C(0x200)
#include <engine/winmap146.h>
#define WRITE_WATCH1411 UINT64_C(0x800)
#define PAGE_DIRTY1411 UINT64_C(0x40)
#define PAGE_LOCKED1411 (UINT64_C(1)<<52)
#define PAGE_UNCOMMITTED1411 (UINT64_C(1)<<53)
#define VIRTUAL141_PAGES (32768u+W8_LARGE_VM_MAX1411/4096u)
#define OWN8 (ENGINE_PHYSICAL_PAGE_WORDS*64u)
#define WRITE8_PAGES 2048u
#define TRAP8 (KERNEL_STACK+0x80000)
typedef struct {char path[256];uint64_t position,size;unsigned live,write,object,access,share,generation,legacy,inherit,shared,mode,token_serial;} file8;
#define THREADS142 16u
#define THREAD_APCS1411 16u
#ifdef ENGINE_M14
#define KERNEL_APCS1413 4u
#define DRIVER_SPIN_DEPTH1413 8u
typedef struct {
 w8_kernel_apc_fn1413 callback;
 uintptr_t context;
 unsigned special;
} kernel_apc1413;
#endif
#define THREAD_STACK142(i) (UINT64_C(0x104000000)+(uint64_t)(i)*0x200000)
#define EXCEPTION_TOP142(i) (UINT64_C(0x108000000)+((uint64_t)(i)+1)*0x200000)
#define THREAD_TEB142(i) (W8_TEB+(uint64_t)(i)*0x10000)
enum {T142_FREE,T142_READY,T142_SLEEP,T142_PARK,T142_SUSPENDED,T142_EXITED,T142_OBJECT,T143_FILELOCK,T144_GUI,T147_PIPE,T24_WAIT};
typedef struct {
 trap_frame frame;_Alignas(16) uint8_t fx[512];
 uint64_t deadline,address,teb,low,top,committed_stack_low;
 unsigned state,generation,code,closed,exiting,exception_depth;
#ifdef ENGINE_M14
 unsigned apartment_refs36,apartment_model36,ole_refs36;
#endif
 int priority;
 unsigned wake_boost,suspend_extra;
 uint64_t created_time,exit_time,scheduled_ticks,scheduled_cycles;
 uint64_t apcs[THREAD_APCS1411][2];
 unsigned apc_head,apc_count,alertable;
 unsigned message_wait_mask,critical_region_depth;
#ifdef ENGINE_M14
 unsigned driver_fast_mutex_depth1413;
#endif
#ifdef ENGINE_M14
 kernel_apc1413 kernel_apcs[KERNEL_APCS1413];
 unsigned kernel_apc_count;
 unsigned driver_spin_count1413,driver_spin_ticks1413;
 uint64_t driver_spins1413[DRIVER_SPIN_DEPTH1413];
#endif
 uint64_t exception_stack,exception_packets[4],wait_handles[32];unsigned wait_count,wait_all,stack_guarantee;
} thread142;
typedef struct {unsigned live,generation,object,kind,access;} process_handle142;
typedef struct {unsigned live,generation,object,access;} sync_cap142;
typedef struct {unsigned live,generation,object,access;} registry_cap143;
/* Windows execution currently has a single dispatch context. Index zero
 * identifies that worker, not a physical APIC ID or total host CPU count. */
enum {WINDOWS_WORKER36=0,WINDOWS_ONLINE36=1u<<WINDOWS_WORKER36};
typedef struct {unsigned priority_class36,affinity36,used,pid,live,code,primary_id,primary_done,primary_code,refs,slot,parent_pid,compat_x86,service_connected1411;
#ifdef ENGINE_M14
 unsigned msi_child19,output_error19,input_idle36;
 engine_sha256_context stdout19;
#endif
} process_object142;
#ifdef ENGINE_M14
enum {DEPENDENCY_UNCHECKED1412, DEPENDENCY_ABSENT1412, DEPENDENCY_MATCHED1412};
#endif
typedef struct {
 uint64_t shared_clock_page;
 uint64_t owned[ENGINE_PHYSICAL_PAGE_WORDS],cr3,pd,entry,virtual_pages,lazy_faults;
#ifdef ENGINE_M14
 uint64_t scheduled_cycles36;
#endif
 unsigned resident_pages,peak_resident_pages,commit_pages,peak_commit_pages;
 unsigned count,cancel,created_root,current,cursor,object;
 unsigned disable_priority_boost,report_flags;
#ifdef ENGINE_M14
 uint64_t app_generation1410;
 uint64_t usb_interface_device1413;
 uint64_t usb_interface_session1413;
 uint32_t usb_idle_timeout1413,usb_drips_flags1413,usb_transfer_pending1413;
 uint64_t usb_idle_deadline1413;
 uint32_t mdl_pin_serial1413;
 struct {uint64_t address,bytes;uint32_t token;} mdl_pins1413[16];
 struct {uint64_t address,bytes;uint32_t pin;} mdl_views1413[8];
 unsigned app_admission1410,dependency_resolution1412,bootstrap_source1412;
 char setup_id1412[33];
 unsigned setup_published1412;
 unsigned trace_api36,trace_count36;
 unsigned search_flags36;
 char *search_dir36;
 uint64_t crt_dialog36;
 unsigned crt_type36,crt_error_mode36;
 unsigned compat_x86,compat_error[THREADS142],compat_filter;
 uint64_t compat_exception[THREADS142];
 uint32_t compat_signals36[THREADS142][3];
 uint32_t exit_count36,exit_callbacks36[64];
 void *dll25;
 char *cwd36;
 struct search36 *searches36;
 unsigned search_generation36;
 uint64_t tls24;
 unsigned event_generation24,events24[32];
 uint16_t *compat_regions22;
 struct crt_slab36 *crt36[32];
 uint32_t compat_image36,compat_size36,compat_headers36,seal_mask36,file_oem36;
 struct {uint32_t start,end;} compat_data36[32];
 unsigned install_authority147,exe_context148,image_pin148,exe_child_error148;
 char app_id1410[39];
 char named_owner1410[256];
 char service_name1411[256];
 w8_service_status1411 service_status1411;
 unsigned service_stop_requested1411,service_stop_pending1411,background_service1411;
 uint32_t thread_access36[16];
 uint64_t thread_duplicates1411[16];
 uint32_t thread_duplicate_targets1411[16],thread_duplicate_serial1411;
#endif
 process_handle142 handles[32];sync_cap142 sync_handles[64];registry_cap143 registry_handles[32];
 struct {uint32_t handle,access;} profile_tokens36[32];
 uint32_t profile_generation36;
 uint64_t exception_entry,wait_epoch;file8 files[32];thread142 threads[THREADS142];w8_mailbox input;char image_name148[64];
 _Alignas(16) w8_info child_info;
} private_space142;
#ifdef ENGINE_M14
#define SPACES142 7u
#else
#define SPACES142 4u
#endif
#define META_PAGES142 48u
#define META_BASE142(i) (KERNEL_STACK+0x90000+(uint64_t)(i)*META_PAGES142*4096)
_Static_assert(offsetof(private_space142,child_info)+sizeof(w8_info)==sizeof(private_space142),"Child output must remain the optional metadata tail");
_Static_assert(sizeof(private_space142)<=META_PAGES142*4096,"Windows metadata exceeds its bounded kernel slab");
static private_space142 *spaces142[SPACES142];
static uint64_t metadata_backing142[SPACES142][META_PAGES142];
static unsigned metadata_pages142[SPACES142],active_space142,generation142;
static process_object142 process_objects142[32];
static unsigned process_id142=8,process_handle_generation142,space_cursor142,root_terminal142,root_waiting142;
static char root_end_message142[192];
static unsigned ready8,quantum8;
static trap_frame context8;static _Alignas(16) uint8_t fx8[512];static uint8_t pic8;
static uint64_t old_gs8;static w8_info info8;static w8_info*const root_info142=&info8;static uint8_t io8[4096];
/* Job indices outlive a root process while its children run. Slot zero
 * remains the exclusive maintenance / primary launcher. */
#define JOBS142 5u
static unsigned group142[SPACES142],leader142[SPACES142],selected142;
/* The desktop retains bounded output history after the last worker exits.
 * Allocate once outside the boot image, never per launch or per service. */
static w8_info *extra_jobs142;
#ifdef ENGINE_M14
static unsigned ensure_history142(void){
 if(!extra_jobs142)extra_jobs142=(void*)(uintptr_t)pages_alloc_run(
    ((JOBS142-1)*sizeof(w8_info)+4095)/4096);
 return extra_jobs142!=0;
}
#endif
static unsigned terminal142[JOBS142];
static w8_info *job142(unsigned g){return g?&extra_jobs142[g-1]:root_info142;}
static w8_info *current_info142(void){
 if(!active_space142)return root_info142;
 if(leader142[active_space142])return job142(group142[active_space142]);
 return &spaces142[active_space142]->child_info;
}
#define info8 (*current_info142())
extern void timer_claim142(unsigned,unsigned);
static unsigned timer_needed142,sync_resident142,file_resident143,registry_resident143,ui_resident144,clipboard_resident144,mapping_resident146,pipe_resident147,exe_resident148;
static void refresh_sync_waits142(void);
static unsigned sync_deadline_needed142(void);
static void release_sync_grants142(void);
#ifdef ENGINE_M14
static void mapping_release146(void);
static void pipe_release147(void);
static unsigned mapping_name_taken146(const uint16_t*);
#endif
volatile unsigned w8_active;
uint64_t w8_saved_rsp,w8_kernel_cr3;
#ifdef ENGINE_M14
/* Inherited by children from kernel-owned admission data. */
static unsigned app_generation1410(const char *root,unsigned reserve,uint64_t *generation);
static unsigned app_context_matches1410(const private_space142 *space,unsigned allow_uninstalled_preview){
 char root[256];uint64_t generation=0;
 return space&&space->app_admission1410&&space->named_owner1410[0]&&
        win_product_make147(root,sizeof(root),space->app_id1410)&&
        !app_generation1410(root,0,&generation)&&generation==space->app_generation1410&&
        (generation||(allow_uninstalled_preview&&(space->app_admission1410==W8_PREVIEW||
                                                  space->app_admission1410==W8_INSPECT)));
}
static unsigned app_context_current1410(const private_space142 *space){
 return app_context_matches1410(space,0);
}
static unsigned installer_authority147(void){
 const private_space142 *space=spaces142[active_space142];
 return app_context_current1410(space)&&space->install_authority147;
}
static unsigned installer_remove_authority1410(void){
 return installer_authority147()&&spaces142[active_space142]->app_admission1410==W8_REMOVE;
}
static int equal8(const char*,const char*);
static unsigned exe_image_pinned148(const char*path){for(unsigned i=0;i<SPACES142;++i){private_space142*s=spaces142[i];if(s&&s->exe_context148&&s->image_pin148&&process_objects142[s->object].live&&s->image_pin148<=V6_ENTRIES&&equal8(path,m6_volume()->entries[s->image_pin148-1].path))return 1;}return 0;}
/* Count allocated pages and directory entries by product across all profiles. */
#define ASSEMBLY_CACHE_PAGES1411 (64u * 1024u * 1024u / 4096u)
#define ASSEMBLY_CACHE_ENTRIES1411 128u
#define ASSEMBLY_PRODUCT_LENGTH1411 (sizeof("/Applications/Windows/") - 1 + 38u)
static unsigned assembly_path1411(const char *path){
 const char base[]="/Applications/Windows/", cache[]="/.Engacer/Assembly";
 unsigned end=ASSEMBLY_PRODUCT_LENGTH1411+sizeof(cache)-1;
 if(memcmp(path,base,sizeof(base)-1)||
    memcmp(path+ASSEMBLY_PRODUCT_LENGTH1411,cache,sizeof(cache)-1))return 0;
 return !path[end]||path[end]=='/';
}
static unsigned assembly_quota1411(const v6_entry *current,const v6_entry *pending){
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=pending+i,*old=current+i;
  if(!entry->kind||!memcmp(entry,old,sizeof(*entry))||!assembly_path1411(entry->path))continue;
  if(old->kind&&!memcmp(old->path,entry->path,ASSEMBLY_PRODUCT_LENGTH1411)&&
     assembly_path1411(old->path)&&entry->size<=old->size)continue;
  uint64_t pages=0,old_pages=0;
  unsigned entries=0,old_entries=0;
  for(unsigned j=0;j<V6_ENTRIES;++j){
   const v6_entry *next=pending+j,*previous=current+j;
   if(next->kind&&!memcmp(next->path,entry->path,ASSEMBLY_PRODUCT_LENGTH1411)&&
      assembly_path1411(next->path)){
    pages+=next->size/4096+(next->size%4096!=0);++entries;
   }
   if(previous->kind&&!memcmp(previous->path,entry->path,ASSEMBLY_PRODUCT_LENGTH1411)&&
      assembly_path1411(previous->path)){
    old_pages+=previous->size/4096+(previous->size%4096!=0);++old_entries;
   }
  }
  if((pages>ASSEMBLY_CACHE_PAGES1411&&pages>old_pages)||
     (entries>ASSEMBLY_CACHE_ENTRIES1411&&entries>old_entries))return V6_FULL;
 }
 return 0;
}
/* A reviewed image lease protects its actual table entry without a duplicate
 * installer cache or a larger resident table. Bind it only in the EXE broker. */
static unsigned exe_volume_guard148(v6_volume*volume,const char*path,const v6_entry*pending){
 if(volume!=m6_volume())return 0;
 for(unsigned i=0;i<SPACES142;++i){private_space142*s=spaces142[i];if(!s||!s->exe_context148||!s->image_pin148||!process_objects142[s->object].live)continue;
  unsigned index=s->image_pin148-1;if(index>=V6_ENTRIES||volume->entries[index].kind!=1)return V6_BUSY;
  if(pending){if(memcmp(volume->entries+index,pending+index,sizeof(v6_entry)))return V6_BUSY;}
  else if(!path||equal8(path,volume->entries[index].path))return V6_BUSY;
 }
 return pending?assembly_quota1411(volume->entries,pending):0;
}
#endif
#define created_root8 (spaces142[active_space142]->created_root)
#define owned8 (spaces142[active_space142]->owned)
#define cr3_8 (spaces142[active_space142]->cr3)
#define pd8 (spaces142[active_space142]->pd)
#define entry8 (spaces142[active_space142]->entry)
#define count8 (spaces142[active_space142]->count)
#define cancel8 (spaces142[active_space142]->cancel)
#define virtual_pages141 (spaces142[active_space142]->virtual_pages)
#define lazy_faults141 (spaces142[active_space142]->lazy_faults)
#define files8 (spaces142[active_space142]->files)
#define threads142 (spaces142[active_space142]->threads)
#define current142 (spaces142[active_space142]->current)
#define cursor142 (spaces142[active_space142]->cursor)
#define input8 (spaces142[active_space142]->input)

static uint64_t thread_token142(unsigned i){return UINT64_C(0x40000000)|((uint64_t)threads142[i].generation<<8)|i;}
static int thread_access_slot36(uint64_t token,unsigned need){
 if((token&UINT64_C(0xffff000000000000))==W8_THREAD_DUP_TAG1411){
  const private_space142 *space=spaces142[active_space142];
  unsigned cap=token&15;
  if(space->thread_duplicates1411[cap]!=token)return -1;
  unsigned granted=space->thread_access36[cap];
  if(need&&!(granted&need))return -5;
  unsigned target=space->thread_duplicate_targets1411[cap],i=target&255;
  return i<THREADS142&&threads142[i].state&&thread_token142(i)==target?(int)i:-1;
 }
 unsigned i=(unsigned)(token&255);
 return i<THREADS142&&threads142[i].state&&!threads142[i].closed&&threads142[i].generation==((token&UINT64_C(0x3fffffff))>>8)&&(token&UINT64_C(0xffffffffc0000000))==UINT64_C(0x40000000)?(int)i:-1;
}
#ifdef ENGINE_M14
/* Existing unrestricted thread handles retain their behavior. A grant
 * opened by ID must be explicitly understood by each consumer. */
static int thread_slot142(uint64_t token){return thread_access_slot36(token,0x80000000u);}
static int64_t open_local_thread36(uint64_t id,uint64_t access){
 if(access&~UINT64_C(0x100843))return -50;
 unsigned n=(unsigned)id&255;
 if(n>=THREADS142||!threads142[n].state||thread_token142(n)!=id)return -87;
 private_space142*s=spaces142[active_space142];
 unsigned i=0;while(i<16&&s->thread_duplicates1411[i])i++;
 if(i==16||s->thread_duplicate_serial1411==UINT32_MAX)return -8;
 uint64_t h=W8_THREAD_DUP_TAG1411|((uint64_t)++s->thread_duplicate_serial1411<<4)|i;
 s->thread_duplicate_targets1411[i]=(uint32_t)id;
 s->thread_access36[i]=(unsigned)access;
 s->thread_duplicates1411[i]=h;
 return (int64_t)h;
}
static int enqueue_kernel_apc1413(thread142 *thread,kernel_apc1413 apc){
 if(thread->kernel_apc_count==KERNEL_APCS1413)return -1816;
 thread->kernel_apcs[thread->kernel_apc_count++]=apc;
 return 0;
}

int w8_queue_kernel_apc1413(uint32_t process_id,uint64_t thread_id,
                           w8_kernel_apc_fn1413 callback,uintptr_t context,unsigned special){
 if(!process_id||!callback||special>1)return -87;
 unsigned slot=(unsigned)(thread_id&255);
 if(slot>=THREADS142)return -6;
 for(unsigned i=0;i<SPACES142;++i){
  private_space142 *space=spaces142[i];
  if(!space||space->input.process_id!=process_id)continue;
  thread142 *thread=space->threads+slot;
  uint64_t expected=UINT64_C(0x40000000)|((uint64_t)thread->generation<<8)|slot;
  if(thread_id!=expected||thread->state==T142_FREE||thread->state==T142_EXITED||thread->exiting)return -6;
  return enqueue_kernel_apc1413(thread,(kernel_apc1413){callback,context,special});
 }
 return -6;
}

static unsigned kernel_apc_index1413(const thread142 *thread){
 if(thread->driver_spin_count1413||thread->driver_fast_mutex_depth1413)return thread->kernel_apc_count;
 for(unsigned i=0;i<thread->kernel_apc_count;++i)
  if(!thread->critical_region_depth||thread->kernel_apcs[i].special)return i;
 return thread->kernel_apc_count;
}

static unsigned waiting_kernel_apc1413(const thread142 *thread){
 return (thread->state==T142_SLEEP||thread->state==T142_OBJECT)&&
        kernel_apc_index1413(thread)<thread->kernel_apc_count;
}

static unsigned take_kernel_apc1413(thread142 *thread,kernel_apc1413 *apc){
 unsigned i=kernel_apc_index1413(thread);
 if(i==thread->kernel_apc_count)return 0;
 *apc=thread->kernel_apcs[i];
 --thread->kernel_apc_count;
 memmove(thread->kernel_apcs+i,thread->kernel_apcs+i+1,
         (thread->kernel_apc_count-i)*sizeof(*apc));
 thread->kernel_apcs[thread->kernel_apc_count]=(kernel_apc1413){0};
 return 1;
}

static void dispatch_kernel_apcs1413(thread142 *thread){
 for(unsigned n=0;n<KERNEL_APCS1413;++n){
  kernel_apc1413 apc;
  if(!take_kernel_apc1413(thread,&apc))break;
  apc.callback(apc.context);
 }
}

/* Run a kernel callback for a blocked thread without completing its wait. */
static void dispatch_waiting_kernel_apc1413(void){
 unsigned saved_space=active_space142;
 for(unsigned p=0;p<SPACES142;++p)if(spaces142[p]){
  for(unsigned i=0;i<THREADS142;++i){
   thread142 *thread=spaces142[p]->threads+i;
   if(!waiting_kernel_apc1413(thread))continue;
   active_space142=p;
   unsigned saved_thread=current142;
   current142=i;
   dispatch_kernel_apcs1413(thread);
   current142=saved_thread;
   active_space142=saved_space;
   return;
  }
 }
}
#endif
static void save_thread142(void){threads142[current142].frame=context8;memcpy(threads142[current142].fx,fx8,512);}
static int scheduling_priority142(const thread142 *thread){
 return thread->priority+(thread->wake_boost&&thread->priority> -15&&thread->priority<15);
}
static int choose_thread142(void){
 uint64_t now=m3_clock_ticks()*10;
 for(unsigned i=0;i<THREADS142;++i){thread142*t=threads142+i;if((t->state==T142_SLEEP||t->state==T142_PARK||t->state==T24_WAIT||t->state==T144_GUI)&&t->deadline!=UINT64_MAX&&now>=t->deadline){t->frame.rax=(t->state==T142_PARK||t->state==T24_WAIT)?258:0;t->state=T142_READY;}}
 unsigned selected=THREADS142;
 for(unsigned n=0;n<THREADS142;++n){
  unsigned i=(cursor142+n)%THREADS142;
  if(threads142[i].state==T142_READY&&
     (selected==THREADS142||scheduling_priority142(threads142+i)>scheduling_priority142(threads142+selected)))
   selected=i;
 }
 if(selected==THREADS142)return 0;
 threads142[selected].wake_boost=0;
 current142=selected;cursor142=(selected+1)%THREADS142;
 context8=threads142[selected].frame;
 memcpy(fx8,threads142[selected].fx,512);
 return 1;
}
extern void w8_enter(trap_frame*,uint64_t);
extern NORETURN void w8_escape(void);
extern uint64_t kernel_entry_pt(void);
extern const char windows8_licenses[];
extern const uint8_t windows8_runtime_image[];extern const unsigned windows8_runtime_size;
#ifdef ENGINE_M14
#include <engine/winbundle147.h>
static const uint8_t *windows147_msi_image,*windows147_msiexec_image,*windows147_runtime_image,*windows147_xcopy_image,*windows147_cmd_image;
static unsigned windows147_msi_size,windows147_msiexec_size,windows147_runtime_size,windows147_xcopy_size,windows147_cmd_size;
#define windows8_runtime_image windows147_runtime_image
#define windows8_runtime_size windows147_runtime_size
unsigned w8_boot_services147(const winbundle147*b){uint8_t hash[32];if(!b||!b->dll||!b->exe||!b->runtime||!b->xcopy||!b->cmd)return 1;
 engine_sha256(b->dll,b->dll_size,hash);if(memcmp(hash,b->dll_hash,32))return 1;
 engine_sha256(b->exe,b->exe_size,hash);if(memcmp(hash,b->exe_hash,32))return 1;
 engine_sha256(b->runtime,b->runtime_size,hash);if(memcmp(hash,b->runtime_hash,32))return 1;
 engine_sha256(b->xcopy,b->xcopy_size,hash);if(memcmp(hash,b->xcopy_hash,32))return 1;
 engine_sha256(b->cmd,b->cmd_size,hash);if(memcmp(hash,b->cmd_hash,32))return 1;
 windows147_xcopy_image=b->xcopy;windows147_xcopy_size=b->xcopy_size;windows147_cmd_image=b->cmd;windows147_cmd_size=b->cmd_size;
 windows147_runtime_image=b->runtime;windows147_runtime_size=b->runtime_size;
 windows147_msi_image=b->dll;windows147_msi_size=b->dll_size;windows147_msiexec_image=b->exe;windows147_msiexec_size=b->exe_size;
 serial_text("M147_BOOT_SERVICE_DIGESTS_OK\n");return 0;}
#endif
static void group_peak142(void);
/* Shared supervisor-only upper-half pages; no idle allocation per process slot. */
#ifdef ENGINE_M14
/* Console membership lives beyond the lifetime of the creating process.
 * One title per console. Each live space can join at most one. */
typedef struct {unsigned refs,length;uint64_t pages[16];} console36;
static console36 consoles36[SPACES142],*membership36[SPACES142];
static void leave_console36(unsigned slot){
 console36*old=membership36[slot];membership36[slot]=0;
 if(old&&!--old->refs){
  for(unsigned i=0;i<16;i++)if(old->pages[i])page_free(old->pages[i]);
  memset(old,0,sizeof(*old));
 }
}
static void new_console36(unsigned slot){
 for(unsigned i=0;i<SPACES142;i++)if(!consoles36[i].refs){
  membership36[slot]=consoles36+i;consoles36[i].refs=1;return;
 }
}
#endif
#ifdef ENGINE_M14
/* Live process registration, owned by the kernel and cleared at teardown. */
typedef struct {unsigned length,flags;uint16_t arguments[1025];} restart_info36;
static restart_info36 restart_table36[SPACES142];
static void release_uart36(unsigned slot);
#endif
static void free_space142(unsigned slot){
#ifdef ENGINE_M14
 memset(&restart_table36[slot],0,sizeof(restart_table36[slot]));
 release_uart36(slot);
 leave_console36(slot);
#endif
 uint64_t base=META_BASE142(slot),*pt=(void*)(uintptr_t)kernel_entry_pt();spaces142[slot]=0;
 while(metadata_pages142[slot]){unsigned i=--metadata_pages142[slot];uint64_t va=base+(uint64_t)i*4096;pt[((va>>12)&511)]=0;__asm__ volatile("invlpg (%0)"::"r"(va):"memory");page_free(metadata_backing142[slot][i]);metadata_backing142[slot][i]=0;}
}
#ifdef ENGINE_M14
/* Per-space counters are separate from the shared job output buffer. */
typedef struct {
 uint64_t peak,slots,high_hints,first_hint,last_hint,reserves,after_hint,after_size;
} task_usage;
static task_usage task_usage_by_slot[SPACES142];
static void usage_value(const char *label,uint64_t value){serial_text(label);serial_hex(value);}
static void usage_failure(const char *reason){
 serial_text("W8_RESOURCE_FAILURE reason=");serial_text(reason);
 usage_value(" slot=",active_space142);serial_text("\n");
}
static void usage_snapshot(const char *event){
 v6_volume *v=m6_volume();
 if(!v||!spaces142[active_space142])return;
 task_usage *u=task_usage_by_slot+active_space142;
 uint64_t entries=0,files=0,bytes=0,blocks=0,slots=0;
 for(unsigned i=0;i<SPACES142;++i)slots+=spaces142[i]!=0;
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *e=v->entries+i;
  if(!e->kind)continue;
  ++entries;
  if(e->kind!=1)continue;
  ++files;bytes+=e->size;blocks+=e->size/V6_PAGE+(e->size%V6_PAGE!=0);
 }
 serial_text("W8_RESOURCES event=");serial_text(event);
 usage_value(" pid=",input8.process_id);usage_value(" command=",input8.command);
 usage_value(" slot=",active_space142);usage_value(" slots=",slots);
 usage_value(" slots_peak=",u->slots);usage_value(" slots_max=",SPACES142);
 usage_value(" pages=",count8+metadata_pages142[active_space142]);usage_value(" peak=",u->peak);
 usage_value(" entries=",entries);usage_value(" entries_max=",V6_ENTRIES);
 usage_value(" files=",files);usage_value(" bytes=",bytes);usage_value(" blocks=",blocks);
 usage_value(" data_blocks=",v->blocks-V6_DATA_START);
 usage_value(" high_hints=",u->high_hints);usage_value(" ceiling=",W8_LIMIT);
 usage_value(" first_hint=",u->first_hint);usage_value(" last_hint=",u->last_hint);
 usage_value(" reserves=",u->reserves);usage_value(" next_base=",u->after_hint);
 usage_value(" next_size=",u->after_size);serial_text("\n");
}
#else
#define usage_failure(reason) ((void)0)
#define usage_snapshot(event) ((void)0)
#endif
static unsigned allocate_space142(unsigned slot){
 if(slot>=SPACES142||spaces142[slot])return 1;unsigned bytes=slot?sizeof(private_space142):offsetof(private_space142,child_info);unsigned pages=(bytes+4095)/4096;
 uint64_t base=META_BASE142(slot),*pt=(void*)(uintptr_t)kernel_entry_pt();
 for(unsigned i=0;i<pages;++i)if(pt[(((base>>12)+i)&511)])return 1;
 for(unsigned i=0;i<pages;++i){uint64_t physical=page_alloc();if(!physical){free_space142(slot);return 1;}metadata_backing142[slot][i]=physical;++metadata_pages142[slot];group_peak142();uint64_t va=base+(uint64_t)i*4096;pt[((va>>12)&511)]=physical|3|NX;__asm__ volatile("invlpg (%0)"::"r"(va):"memory");}
 spaces142[slot]=(void*)(uintptr_t)base;active_space142=slot;
#ifdef ENGINE_M14
 task_usage_by_slot[slot]=(task_usage){.peak=pages};
 unsigned live=0;
 for(unsigned i=0;i<SPACES142;++i)live+=spaces142[i]!=0;
 for(unsigned i=0;i<SPACES142;++i)
  if(spaces142[i]&&task_usage_by_slot[i].slots<live)task_usage_by_slot[i].slots=live;
#endif
 return 0;
}
static unsigned terminated142(const char*s,unsigned cap){for(unsigned i=0;i<cap;++i)if(!s[i])return 1;return 0;}
static unsigned length8(const char*s){unsigned n=0;while(s[n])++n;return n;}
static int equal8(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
static void copy8(char*out,const char*in,unsigned cap){unsigned n=0;while(n+1<cap&&in[n]){out[n]=in[n];++n;}out[n]=0;}
static int prefix8(const char*p,const char*root){unsigned n=length8(root);return n&&(!memcmp(p,root,n))&&(p[n]=='/'||!p[n]);}
static void group_peak142(void){uint64_t total=sync_resident142+file_resident143+registry_resident143+ui_resident144+clipboard_resident144+mapping_resident146+pipe_resident147+exe_resident148;for(unsigned i=0;i<SPACES142;++i){total+=metadata_pages142[i];if(spaces142[i])total+=spaces142[i]->count;}if(total>root_info142->peak_pages)root_info142->peak_pages=total;}
static void peak8(void){
#ifdef ENGINE_M14
 uint64_t pages=(uint64_t)count8+metadata_pages142[active_space142];
 if(task_usage_by_slot[active_space142].peak<pages)task_usage_by_slot[active_space142].peak=pages;
#endif
 if((uint64_t)count8+metadata_pages142[active_space142]>info8.peak_pages)info8.peak_pages=(uint64_t)count8+metadata_pages142[active_space142];group_peak142();}
/* Indexed by physical frame. Each private space tracks its own allocations
 * in the same geometry as the kernel page allocator. */
static uint64_t allocate8(void){
 uint64_t p=page_alloc();
 if(!p){usage_failure("physical_page_unavailable");return 0;}
 unsigned frame=(unsigned)(p>>12);
 owned8[frame/64]|=UINT64_C(1)<<(frame%64);
 ++count8;peak8();return p;
}
static unsigned user_range8(uint64_t address,uint64_t bytes){
#ifdef ENGINE_M14
 const private_space142 *space=spaces142[active_space142];
#ifndef ENGINE_SETUP_MEDIA75
 if(space->compat_x86&&space->compat_size36&&w8_fixed_pe_range1412(address,bytes)){
  uint64_t delta=address-space->compat_image36;
  return delta<space->compat_size36&&bytes<=space->compat_size36-delta;
 }
#endif
 return w8_user_range1410(space->compat_x86,address,bytes);
#else
 return w8_user_range1410(0,address,bytes);
#endif
}
static void free_owned8(uint64_t page);
#if defined(ENGINE_M14) && !defined(ENGINE_SETUP_MEDIA75)
_Static_assert((W8_FIXED_PE_BASE1412>>21)==((W8_FIXED_PE_LIMIT1412-1)>>21),
               "The fixed PE window requires one private page table");
static uint64_t fixed_pe_directory1412(unsigned create){
 const uint64_t mask=UINT64_C(0x000ffffffffff000);
 const uint64_t *top=(const void *)(uintptr_t)cr3_8;
 uint64_t *branches=(void *)(uintptr_t)(top[0]&mask);
 if(branches[0]&4)return branches[0]&mask;
 if(!create)return 0;
 const unsigned index=(unsigned)(W8_FIXED_PE_BASE1412>>21);
 const uint64_t *identity=(const void *)(uintptr_t)kernel_pd(0);
 if((identity[index]&0x81)!=1)return 0;
 uint64_t directory=allocate8(),table=allocate8();
 if(!directory||!table){
  if(directory)free_owned8(directory);
  if(table)free_owned8(table);
  return 0;
 }
 uint64_t *pd=(void *)(uintptr_t)directory,*pt=(void *)(uintptr_t)table;
 const uint64_t *identity_pt=(const void *)(uintptr_t)(identity[index]&mask);
 for(unsigned i=0;i<512;++i){pd[i]=identity[i]&~UINT64_C(4);pt[i]=identity_pt[i]&~UINT64_C(4);}
 memset(pt,0,(W8_FIXED_PE_LIMIT1412-W8_FIXED_PE_BASE1412)/4096*sizeof(*pt));
 pd[index]=table|7;
 branches[0]=directory|7;
 return directory;
}
#endif
static uint64_t *pte8(uint64_t va,unsigned create){
 if(!user_range8(va,1))return 0;
 uint64_t directory=pd8;
#if defined(ENGINE_M14) && !defined(ENGINE_SETUP_MEDIA75)
 if(w8_fixed_pe_range1412(va,1)){
  directory=fixed_pe_directory1412(create);
  if(!directory)return 0;
 }
#endif
 if(va>=W8_UPPER_PD_BASE){
  const uint64_t *top=(const void *)(uintptr_t)cr3_8;
  uint64_t *branch=(void *)(uintptr_t)(top[0]&UINT64_C(0x000ffffffffff000));
  directory=branch[va>>30]&UINT64_C(0x000ffffffffff000);
  if(!directory&&create){
   directory=allocate8();
   if(directory)branch[va>>30]=directory|7;
  }
  if(!directory)return 0;
 }
 uint64_t*pd=(void*)(uintptr_t)directory;unsigned at=(unsigned)((va>>21)&511);uint64_t page=pd[at]&UINT64_C(0x000ffffffffff000);
 if(!page&&create){page=allocate8();if(!page)return 0;pd[at]=page|7;}return page?(uint64_t*)(uintptr_t)page+((va>>12)&511):0;
}
#ifdef ENGINE_M14
static uint64_t commit_peak36;
static uint64_t charged_pages36(page_stats stats){
 uint64_t charged=stats.current_pages;
 for(unsigned i=0;i<SPACES142;i++){
  const private_space142*s=spaces142[i];
  if(s&&s->commit_pages>s->resident_pages)charged+=s->commit_pages-s->resident_pages;
 }
 if(stats.peak_pages>commit_peak36)commit_peak36=stats.peak_pages;
 if(charged>commit_peak36)commit_peak36=charged;
 return charged;
}
#endif
static void account_memory1411(int resident,int committed){
 private_space142 *space=spaces142[active_space142];
 space->resident_pages+=resident;
 space->commit_pages+=committed;
#ifdef ENGINE_M14
 if(committed>resident)charged_pages36(pages_stats());
#endif
 if(space->resident_pages>space->peak_resident_pages)
  space->peak_resident_pages=space->resident_pages;
 if(space->commit_pages>space->peak_commit_pages)
  space->peak_commit_pages=space->commit_pages;
}
#ifdef ENGINE_M14
#define MDL_VIEW_BASE1413 UINT64_C(0x139000000)
#define MDL_VIEW_STRIDE1413 (W8_MDL_MAX_BYTES1413+4096u)
static unsigned mdl_view_range1413(uint64_t address,uint64_t bytes){
 return address<MDL_VIEW_BASE1413+8u*MDL_VIEW_STRIDE1413&&
        bytes>MDL_VIEW_BASE1413-(address<MDL_VIEW_BASE1413?address:MDL_VIEW_BASE1413);
}
#endif
#define PE32_ARENA22 UINT32_C(0x48000000)
#define PE32_BLOCKS22 2048u
#define PE32_END36 (PE32_ARENA22+UINT64_C(65536)*PE32_BLOCKS22)
_Static_assert(PE32_BLOCKS22*16u<=65535u,"PE32 allocation lengths fit page counts");
static uint64_t mapping_limit141(uint64_t start,uint64_t bytes){
 /* A private i386 allocation is bounded by the actual arena, page budget
  * and free contiguous blocks. Keep all other mappings on their own policy. */
 if(start>=PE32_ARENA22&&start<PE32_END36&&spaces142[active_space142]&&
    spaces142[active_space142]->compat_x86)return PE32_END36-start;
 if(start>=W8_PE_ARENA_BASE&&start<W8_HEAP&&bytes<=W8_HEAP-start)
  return W8_PE_ARENA_BYTES;
 return 32u*1024u*1024u;
}
static unsigned reserve141(uint64_t va,uint64_t bytes,unsigned permissions,unsigned lazy){
 if(!bytes||(va&4095)||(bytes&4095)||!user_range8(va,bytes)||
    bytes>(lazy==2?W8_LARGE_VM_MAX1411:mapping_limit141(va,bytes))||
    (permissions!=1&&permissions!=3&&permissions!=5&&permissions!=7))return 1;
#ifdef ENGINE_M14
 if(mdl_view_range1413(va,bytes)){usage_failure("mdl_view_overlap");return 1;}
#endif
 if(bytes/4096>VIRTUAL141_PAGES-virtual_pages141){usage_failure("virtual_page_budget");return 1;}
 for(uint64_t at=va;at<va+bytes;at+=4096){
  uint64_t*p=pte8(at,1);
  if(!p||*p){usage_failure(p?"address_in_use":"page_table_unavailable");return 1;}
 }
 uint64_t end=va;for(;end<va+bytes;end+=4096){uint64_t*p=pte8(end,0),physical=lazy?0:allocate8();if(!lazy&&!physical)break;*p=physical|(lazy?RESERVED141|4|(lazy==2?PAGE_UNCOMMITTED1411:0):5)|((permissions&2)?2:0)|((permissions&4)?0:NX);}
 if(end<va+bytes){for(uint64_t at=va;at<end;at+=4096){uint64_t*p=pte8(at,0);if(*p&1)free_owned8(*p&UINT64_C(0x000ffffffffff000));*p=0;}return 1;}
 virtual_pages141+=bytes/4096;
 account_memory1411(lazy?0:(int)(bytes/4096),lazy==2?0:(int)(bytes/4096));
 return 0;
}
static unsigned map8(uint64_t va,uint64_t bytes,unsigned permissions){return reserve141(va,bytes,permissions,0);}
static unsigned commit141(uint64_t va,unsigned write,unsigned execute){
 uint64_t*p=pte8(va,0);if(!p||(*p&1)||!(*p&RESERVED141)||(*p&PAGE_UNCOMMITTED1411)||(write&&!(*p&2))||(execute&&(*p&NX)))return 1;
 uint64_t physical=allocate8();if(!physical)return 1;*p=physical|(*p&(NX|6|WRITE_WATCH1411))|1;++lazy_faults141;account_memory1411(1,0);__asm__ volatile("invlpg (%0)"::"r"(va):"memory");return 0;
}
static unsigned user_access142(uint64_t address,uint64_t bytes,uint64_t access){
 if(!bytes||!user_range8(address,bytes)||!access||(access&~UINT64_C(7)))return 0;
 for(uint64_t at=address&~UINT64_C(4095);at<address+bytes;at+=4096){
  const uint64_t *entry=pte8(at,0);
  if(!entry||!(*entry&(1|RESERVED141))||(*entry&PAGE_UNCOMMITTED1411)||
     ((access&2)&&!(*entry&2))||((access&4)&&(*entry&NX)))return 0;
 }
 return 1;
}
static unsigned user8(uint64_t va,void*buffer,unsigned bytes,unsigned to_user){
 if(!user_range8(va,bytes))return 1;uint8_t*b=buffer;
 while(bytes){uint64_t*p=pte8(va,0);if(p&&!(*p&1)&&(*p&RESERVED141)&&commit141(va,to_user,0))return 1;if(!p||!(*p&1)||(to_user&&!(*p&2)))return 1;unsigned n=4096-(unsigned)(va&4095);if(n>bytes)n=bytes;void*physical=(void*)(uintptr_t)((*p&UINT64_C(0x000ffffffffff000))+(va&4095));
  if(to_user){memcpy(physical,b,n);if(*p&WRITE_WATCH1411)*p|=PAGE_DIRTY1411;}else memcpy(b,physical,n);b+=n;va+=n;bytes-=n;}return 0;
}
static unsigned string8(uint64_t va,char*out,unsigned cap){for(unsigned i=0;i<cap;++i){if(user8(va+i,out+i,1,0))return 1;if(!out[i])return 0;}return 1;}
#ifdef ENGINE_M14
static void protected_hash143(const char*,char*);
static unsigned protected_prepare143(const char*);
#endif
#ifdef ENGINE_M14
static unsigned bootstrap_file_grant1412(const char *path){
 const private_space142 *space=spaces142[active_space142];
 return (space->bootstrap_source1412||process_objects142[space->object].msi_child19)&&equal8(path,input8.source);
}
#endif
#ifdef ENGINE_M14
static unsigned setup_scope_active1412(void){
 const private_space142 *space=spaces142[active_space142];
 return space&&space->setup_id1412[0];
}
static void setup_stage_root1412(char root[256]){
 copy8(root,input8.product_root,256);
 unsigned length=length8(root);
 copy8(root+length,"/.Engacer/Setup/",256-length);
 length=length8(root);
 copy8(root+length,spaces142[active_space142]->setup_id1412,256-length);
 if(!spaces142[active_space142]->setup_published1412){
  length=length8(root);
  copy8(root+length,".pending",256-length);
 }
}
#endif
#ifdef ENGINE_M14
static unsigned setup_published_scope1412(void){
 const private_space142 *space=spaces142[active_space142];
 return space&&space->setup_published1412;
}
#endif
#include "path-access147.inc"
#ifdef ENGINE_M14
static unsigned assembly_download_parent1411(const char *parent){
 if(!app_temp_enabled1410())return 0;
 char assembly[256];app_work_root1411("Assembly/",assembly);
 return prefix8(parent,assembly)&&prefix8(parent+length8(assembly),"/dl3");
}
#endif
static const v6_entry *find8(const char*p){v6_volume*v=m6_volume();if(!v)return 0;for(unsigned i=0;i<V6_ENTRIES;++i)if(v->entries[i].kind&&equal8(v->entries[i].path,p))return v->entries+i;return 0;}
#include "path143.inc"
static unsigned exact8(const char*p,uint64_t off,void*out,unsigned n){unsigned got=0;return v6_read(m6_volume(),p,off,out,n,&got)||got!=n;}
static unsigned memory_source8(void*c,uint64_t off,void*out,unsigned n){memcpy(out,(uint8_t*)c+off,n);return 0;}
static uint64_t now8(void);
#include "protected143.inc"
#include "metadata143.inc"
static const uint8_t *boot_package8;static unsigned boot_package_size8;
unsigned w8_boot_package(const void*p,unsigned bytes){static const uint8_t expected[]={0x6d,0xc8,0x22,0x56,0x9e,0x77,0x7d,0x9a,0x3e,0xcd,0x5f,0xfc,0xbc,0x22,0xb5,0x56,0x00,0xaf,0x87,0xe6,0xc5,0xd9,0x81,0x0a,0x64,0xe8,0x56,0x6c,0xf5,0xa4,0xaf,0x9f};uint8_t hash[32];if(bytes!=2003456)return 1;engine_sha256(p,bytes,hash);if(memcmp(hash,expected,32))return 1;boot_package8=p;boot_package_size8=bytes;serial_text("M8_BOOT_MSI_DIGEST_OK\n");return 0;}
unsigned w8_distribute(void*opaque,const char*user){
#ifdef ENGINE_M14
 if(!boot_package8&&!boot_package_size8)return 0; /* Runtime-only media. */
#endif
 if(!boot_package8||!boot_package_size8)return V6_INVALID;char path[256];copy8(path,user,256);unsigned n=length8(path);if(n+27>=256)return V6_INVALID;memcpy(path+n,"/Downloads/7z2606-x64.msi",26);return v6_put(opaque,path,boot_package_size8,memory_source8,(void*)boot_package8);}
unsigned w8_install_runtime(void*opaque){
 v6_volume*v=opaque;unsigned parent=v6_mkdir(v,"/Applications/Windows");if(parent&&parent!=V6_EXISTS)return parent;unsigned s=v6_mkdir(v,"/System/Windows");if(s&&s!=V6_EXISTS)return s;if(!windows8_runtime_size)return V6_INVALID;
 unsigned licenses=length8(windows8_licenses);if(v6_put(v,"/System/Licenses/Windows-runtime-LGPL.txt",licenses,memory_source8,(void*)windows8_licenses)||v6_put(v,"/System/Windows/runtime8.elf",windows8_runtime_size,memory_source8,(void*)windows8_runtime_image))return V6_IO;
#ifdef ENGINE_M14
 if(!windows147_xcopy_size||!windows147_cmd_size)return V6_INVALID;s=v6_mkdir(v,"/System/Windows/Tools");if(s&&s!=V6_EXISTS)return s;
 if(v6_put(v,"/System/Windows/Tools/xcopy.exe",windows147_xcopy_size,memory_source8,(void*)windows147_xcopy_image)||v6_put(v,"/System/Windows/Tools/cmd.exe",windows147_cmd_size,memory_source8,(void*)windows147_cmd_image))return V6_IO;
 if(!windows147_msi_size||!windows147_msiexec_size)return V6_INVALID;s=v6_mkdir(v,"/System/Windows/Installer");if(s&&s!=V6_EXISTS)return s;
 if(v6_put(v,"/System/Windows/Installer/msi.dll",windows147_msi_size,memory_source8,(void*)windows147_msi_image)||v6_put(v,W8_MSIEXEC1412,windows147_msiexec_size,memory_source8,(void*)windows147_msiexec_image))return V6_IO;
#endif
 return 0;
}
static void output_record142(w8_info*record,const char*s,unsigned n){unsigned old=length8(record->output);if(n>W8_TEXT-1){s+=n-(W8_TEXT-1);n=W8_TEXT-1;}if(n>W8_TEXT-1-old){unsigned drop=n-(W8_TEXT-1-old);memmove(record->output,record->output+drop,old-drop);old-=drop;}memcpy(record->output+old,s,n);record->output[old+n]=0;++record->revision;}
static void output8(const char*s,unsigned n){output_record142(&info8,s,n);if(active_space142&&!leader142[active_space142]){
#ifdef ENGINE_M14
 if(spaces142[active_space142]->background_service1411)return;
#endif
 if(group142[active_space142]<JOBS142)output_record142(job142(group142[active_space142]),s,n);
}}
#include "files143.inc"
#ifdef ENGINE_M14
#include "security36.inc"
#endif
static void snapshot8(void){w8_mailbox value;if(user8(W8_MAILBOX,&value,sizeof(value),0))return;
 info8.percent=value.percent<=100?value.percent:0;copy8(info8.product,value.product,sizeof(info8.product));copy8(info8.version,value.version,sizeof(info8.version));copy8(info8.publisher,value.publisher,sizeof(info8.publisher));copy8(info8.code,value.code,sizeof(info8.code));copy8(info8.message,value.message,sizeof(info8.message));info8.files=value.files;info8.total_bytes=value.total_bytes;
#ifdef ENGINE_M14
 memcpy(info8.source_sha147,value.source_sha147,32);info8.profile147=value.profile147&(W8_PROFILE_LEGACY147|W8_PROFILE_GENERIC147|W8_PROFILE_EXE148|W8_PROFILE_MSP1412|W8_PROFILE_APPX1412|W8_PROFILE_SETUP1412|W8_PROFILE_FRAMEWORK1412);info8.registry147=value.registry;info8.shortcuts147=value.shortcuts;info8.features147=value.features;
#endif
++info8.revision;serial_text("M8_PROGRESS percent=");serial_hex(info8.percent);serial_text(" ");serial_text(info8.message);serial_text("\n");}
static void finish8(unsigned status){snapshot8();info8.status=status;info8.state=status?3:2;
 for(unsigned i=0;i<32;++i)if(files8[i].live){unsigned error=close8(i,status?0:1);if(error){(void)close8(i,0);info8.status=error;info8.state=3;copy8(info8.message,"An open file could not be saved.",sizeof(info8.message));}}w8_active=0;w8_escape();}
static void release_grants142(void);
static void registry_release143(void);
#include "ui144.inc"
#ifdef ENGINE_M14
#include "stream147.inc"
#include "print1413.inc"
#include "whp1413.inc"
#include <engine/hardware10.h>
#include <engine/windows/raw_input1413.h>

static int64_t raw_input1413(unsigned operation,uint64_t data,uint64_t size,
                              uint64_t device,uint64_t format){
 uint32_t capacity;
 if(!size||user8(size,&capacity,sizeof(capacity),0))return -998;
 raw1413_device list[RAW1413_SLOTS];
 unsigned count=0;
 for(unsigned i=0;i<RAW1413_SLOTS;++i){
  usb_interface1413 interface;
  if(!usb_interface_snapshot1413(i,&interface)||interface.generation>0xffffffu||
     (interface.identity.boot_protocol!=1&&interface.identity.boot_protocol!=2))continue;
  list[count++]=(raw1413_device){
   .device=((uint64_t)input8.process_id<<32)|((uint64_t)interface.generation<<8)|(i+1),
   .type=interface.identity.boot_protocol==1?RAW1413_KEYBOARD:RAW1413_MOUSE,
  };
 }
 if(operation==W8_RAW_LIST1413){
  if(device||format!=sizeof(raw1413_device))return -87;
  if(!data||capacity<count){
   uint32_t required=count;
   if(user8(size,&required,sizeof(required),1))return -998;
   return data?-122:0;
  }
  return count&&user8(data,list,count*sizeof(*list),1)?-998:(int64_t)count;
 }
 if(operation!=W8_RAW_INFO1413)return -87;
 if(format!=RAW1413_DEVICEINFO)return -50;
 unsigned i=0;
 while(i<count&&list[i].device!=device)++i;
 if(i==count)return -6;
 uint32_t required=sizeof(raw1413_info);
 if(user8(size,&required,sizeof(required),1))return -998;
 if(!data)return 0;
 if(capacity<required)return -122;
 uint32_t input_size;
 if(user8(data,&input_size,sizeof(input_size),0))return -998;
 if(input_size!=required)return -87;
 raw1413_info info={.size=required,.type=list[i].type};
 if(info.type==RAW1413_MOUSE)info.details[1]=3; /* Native boot mouse button mask. */
 return user8(data,&info,sizeof(info),1)?-998:(int64_t)sizeof(info);
}

#endif
#ifdef ENGINE_M14
#include "loop-stream147.inc"
static void usb_abandon1413(uint64_t device);
#endif
static void release8(void){if(!spaces142[active_space142])return;
#ifdef ENGINE_M14
 loop_release147();
 if(spaces142[active_space142]->usb_transfer_pending1413)
  usb_abandon1413(spaces142[active_space142]->usb_interface_device1413);
 audio74_release(input8.process_id);
 release_printer1413();
 release_whp1413();
#ifndef ENGINE_SETUP_MEDIA75
 gpu1413_release(input8.process_id);
#endif
#endif
 ui_release144();release_sync_grants142();release_grants142();file_release143();registry_release143();
#ifdef ENGINE_M14
 stream_release147();
 if(maintenance_authority1410())(void)maintain_call1410(1);
 mapping_release146();pipe_release147();
#endif
 for(unsigned i=0;i<ENGINE_PHYSICAL_PAGE_WORDS&&count8;++i){
  uint64_t bits=owned8[i];
  while(bits){
   unsigned bit=(unsigned)__builtin_ctzll(bits);
   bits&=bits-1;
   page_free(((uint64_t)i*64+bit)*4096);
   --count8;
  }
  owned8[i]=0;
 }
 free_space142(active_space142);
}

static void reap_threads142(void){
 for(unsigned i=0;i<THREADS142;++i){thread142*t=threads142+i;if(t->state!=T142_EXITED)continue;ui_thread_release144(active_space142,i);
  if(t->teb){for(unsigned range=0;range<3;++range){uint64_t low=range==2?t->exception_stack:range?t->teb:t->low,top=range==2?(low?EXCEPTION_TOP142(i):0):range?t->teb+8192:t->top;
   for(uint64_t va=low;va<top;va+=4096){uint64_t*p=pte8(va,0);if(p&&(*p&(1|RESERVED141))){if(*p&1)free_owned8(*p&UINT64_C(0x000ffffffffff000));account_memory1411(-!!(*p&1),-!(*p&PAGE_UNCOMMITTED1411));*p=0;--virtual_pages141;}}
  }t->teb=t->low=t->top=t->exception_stack=0;t->exception_depth=0;}
  if(i&&t->closed){
   const private_space142 *space=spaces142[active_space142];
   unsigned held=0;
   for(unsigned n=0;n<16;++n)
    if(space->thread_duplicates1411[n]&&space->thread_duplicate_targets1411[n]==thread_token142(i))held=1;
   if(!held)memset(t,0,sizeof(*t));
  }
 }
}
#ifdef ENGINE_M14
#include "transaction147.inc"
#endif
static unsigned rollback8(void){
#ifdef ENGINE_M14
 if(spaces142[active_space142]->exe_context148)return 2;
 if(maintenance_authority1410()){
  stream_release147();
  /* Publication swaps the whole tree atomically. Only unpublished scratch
   * remains at this path, even if the guest stopped after commit. */
  return maintenance_discard1412()!=V6_OK;
 }
 if((input8.command==W8_INSTALL||input8.command==W8_REMOVE)&&transaction_pending147()){unsigned pending=transaction_keep147();if(pending)return pending;}
#endif
 if(!created_root8)return 0;
#ifdef ENGINE_M14
 unsigned keep=transaction_keep147();if(keep)return keep;
#endif
 v6_volume*v=m6_volume();
 char plan[256],product[256];copy8(plan,input8.product_root,256);copy8(product,input8.product_root,256);
 unsigned root_length=length8(input8.product_root);memcpy(plan+root_length,"/install.plan",14);memcpy(product+root_length,"/product.bin",13);
 for(unsigned pass=0;pass<V6_ENTRIES;++pass){const char*chosen=0;unsigned longest=0;
  for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*e=v->entries+i;if(e->kind&&prefix8(e->path,input8.product_root)&&!equal8(e->path,input8.product_root)&&!equal8(e->path,plan)&&!equal8(e->path,product)){unsigned n=length8(e->path);if(n>longest){chosen=e->path;longest=n;}}}
  if(!chosen){if(find8(product)&&v6_remove(v,product))return 1;if(find8(plan)&&v6_remove(v,plan))return 1;if(find8(input8.product_root)&&v6_remove(v,input8.product_root))return 1;created_root8=0;return 0;}
  char path[256];copy8(path,chosen,256);if(v6_remove(v,path))return 1;
 }return 1;
}
static unsigned prepare_transition8(void){if(ready8)return 0;uint64_t pages[4];unsigned count=0;for(;count<4;++count)if(!(pages[count]=page_alloc()))break;if(count<4){while(count)page_free(pages[--count]);return 1;}uint64_t*pt=(void*)(uintptr_t)kernel_entry_pt();for(unsigned i=0;i<4;++i)pt[((TRAP8>>12)&511)+i]=pages[i]|3|NX;ready8=1;return 0;}
#ifdef ENGINE_M14
/* Keep the counter outside the product tree so removal cannot recycle it.
 * An admitted install reserves an epoch before any installer code can run.
 * Failed or cancelled installs may leave gaps.
 */
static unsigned app_generation1410(const char *root, unsigned reserve, uint64_t *generation){
 const char directory[]="/Data/Windows/InstallGenerations";
 char path[256];
 copy8(path,directory,sizeof(path));
 path_append143(path,"/",sizeof(path));
 path_append143(path,root+sizeof(WIN_PRODUCT_BASE147)-1,sizeof(path));
 const v6_entry *entry=find8(path);
 *generation=0;
 if(entry&&(entry->kind!=1||entry->size!=sizeof(*generation)||
    v6_verify(m6_volume(),path)||exact8(path,0,generation,sizeof(*generation))||
    !*generation))return V6_INVALID;
 if(!reserve)return V6_OK;
 if(*generation==UINT64_MAX)return V6_FULL;
 if(protected_prepare143(directory))return V6_IO;
 /* Do not admit a replacement process under a generation that was
  * only computed in memory. Confirm the new record through V6 first. */
 uint64_t next=*generation+1,stored=0;
 unsigned status=v6_put(m6_volume(),path,sizeof(next),memory_source8,&next);
 if(status)return status;
 entry=find8(path);
 if(!entry||entry->kind!=1||entry->size!=sizeof(stored)||
    v6_verify(m6_volume(),path)||exact8(path,0,&stored,sizeof(stored))||
    stored!=next)return V6_IO;
 *generation=stored;
 return V6_OK;
}
#include "stage18.inc"
static unsigned component_target_parent1412(const char *root,char parent[256]){
 char owner[39];
 return win_component_owner1412(root,owner,0)&&win_product_make147(parent,256,owner);
}
unsigned w8_capture_install_target1412(unsigned command,const char *root,const char *user,
                                       w8_install_target1412 *target){
 if(command!=W8_INSTALL&&command!=W8_REMOVE&&command!=W8_REPAIR1410&&command!=W8_UPDATE1410)return V6_INVALID;
 char parent[256];
 unsigned component=component_target_parent1412(root,parent);
 if(!target||(!win_product_root147(root)&&(!component||(command!=W8_REMOVE&&command!=W8_REPAIR1410&&command!=W8_UPDATE1410)))||
    !user||length8(user)>223||!prefix8(user,"/Users"))return V6_INVALID;
 const v6_entry *entry=find8(root);
 if(entry&&entry->kind!=2)return V6_INVALID;
 uint64_t generation;
 unsigned status=app_generation1410(component?parent:root,0,&generation);
 if(status)return status;
 if(component&&!generation)return V6_NOTFOUND;
 if(command==W8_INSTALL&&(!entry||!generation))return V6_NOTFOUND;
 *target=(w8_install_target1412){0};
 copy8(target->root,root,sizeof(target->root));
 copy8(target->user,user,sizeof(target->user));
 target->command=command;
 target->generation=generation;
 target->directory_present=entry!=0;
 return V6_OK;
}

static unsigned w8_install_target_current1412(unsigned command,const char *root,const char *user,
                                               const w8_install_target1412 *target){
 if(!root||!user||!target||command!=target->command||
    !equal8(root,target->root)||!equal8(user,target->user))return 0;
 const v6_entry *entry=find8(root);
 if((entry&&entry->kind!=2)||((entry!=0)!=target->directory_present))return 0;
 uint64_t generation;
 char parent[256];unsigned component=component_target_parent1412(root,parent);
 return !app_generation1410(component?parent:root,0,&generation)&&generation==target->generation;
}

/* Both strings come from the kernel launch request, outside the user mailbox. */
static void hash_app_owner1412(char out[65],const char app[39],const char *user,uint64_t generation){
 uint8_t digest[32];engine_sha256_context hash;
 static const char hex[]="0123456789abcdef";
 engine_sha256_init(&hash);
 engine_sha256_update(&hash,user,length8(user)+1);
 engine_sha256_update(&hash,app,39);
 engine_sha256_update(&hash,&generation,sizeof(generation));
 engine_sha256_final(&hash,digest);
 for(unsigned i=0;i<32;++i){out[i*2]=hex[digest[i]>>4];out[i*2+1]=hex[digest[i]&15];}
 out[64]=0;
}
static void init_app_owner1410(private_space142 *space,const char *root,const char *user){
 memcpy(space->app_id1410,root+sizeof(WIN_PRODUCT_BASE147)-1,sizeof(space->app_id1410));
 memset(space->named_owner1410,0,sizeof(space->named_owner1410));
 hash_app_owner1412(space->named_owner1410,space->app_id1410,user,space->app_generation1410);
}
typedef struct {
 uint64_t generation;
 char owner[65];
 w8_dependency_request1412 requirement;
} dependency_record1412;

static unsigned valid_dependency_component1412(const w8_dependency_request1412 *request){
 if((request->machine!=0x8664&&request->machine!=0x14c)||
    !request->component[0]||request->component[0]=='.')return 0;
 unsigned i=0;
 for(;i<sizeof(request->component)&&request->component[i];++i){
  uint8_t c=request->component[i];
  if(c<32||c=='/'||c==92||c==':')return 0;
 }
 if(i==sizeof(request->component))return 0;
 if(w8_direct_import13(request))
  return (!request->error||request->error==126)&&i>4&&win_tx_equal147(request->component+i-4,".dll");
 for(i=0;i<4;++i)if(request->version[i]>65535)return 0;
 return 1;
}

static unsigned valid_dependency_request1412(const w8_dependency_request1412 *request){
 return request->error&&valid_dependency_component1412(request);
}

static unsigned app_owner_root1412(const private_space142 *space,char root[256]){
 return win_product_make147(root,256,space->app_id1410);
}
static unsigned device_space_installation_current1413(const private_space142 *space){
 char root[256];
 uint64_t generation;
 if(!app_owner_root1412(space,root))return 0;
 if(space->background_service1411){
  const v6_entry *bundle=find8(root);
  if(!bundle||bundle->kind!=2)return 0;
 }
 return !app_generation1410(root,0,&generation)&&generation==space->app_generation1410;
}

static unsigned device_installation_current1413(void){
 return device_space_installation_current1413(spaces142[active_space142]);
}

enum { USB_VENDOR_TOKEN1413=128 };

static void usb_abandon1413(uint64_t device){
 unsigned slot=(unsigned)(device&127);
 if(slot&&(device&USB_VENDOR_TOKEN1413))
  (void)usb_vendor_async1413(slot-1,(device>>8)&0xffffffu,W8_USB_INTERFACE_BULK_CANCEL1413,0,0,0,0);
}

static unsigned usb_session_device1413(uint64_t device,usb_interface1413 *snapshot){
 unsigned slot=(unsigned)(device&127);
 if((device>>32)!=input8.process_id||!slot||slot>RAW1413_SLOTS||
    !usb_interface_snapshot1413(slot-1,snapshot)||
    snapshot->generation!=((device>>8)&0xffffffu))return 0;
 if(device&USB_VENDOR_TOKEN1413)return snapshot->vendor;
 return snapshot->identity.boot_protocol==1||snapshot->identity.boot_protocol==2;
}

static int64_t usb_nodes36(uint64_t token,uint64_t output,uint64_t bytes,unsigned vendor_only){
 if(token||bytes%sizeof(w8_usb_vendor_device1413)||
    bytes>RAW1413_SLOTS*sizeof(w8_usb_vendor_device1413)||(!output&&bytes))return -87;
 w8_usb_vendor_device1413 list[RAW1413_SLOTS];
 unsigned count=0;
 for(unsigned i=0;i<RAW1413_SLOTS;++i){
  usb_interface1413 snapshot;
  if(!usb_interface_snapshot1413(i,&snapshot)||(vendor_only&&!snapshot.vendor)||
     snapshot.generation>0xffffffu)continue;
  list[count++]=(w8_usb_vendor_device1413){
   .device=((uint64_t)input8.process_id<<32)|((uint64_t)snapshot.generation<<8)|
           USB_VENDOR_TOKEN1413|(i+1),
   .identity=snapshot.identity
  };
 }
 if(!output)return count;
 if(bytes<count*sizeof(*list))return -122;
 return count&&user8(output,list,count*sizeof(*list),1)?-998:(int64_t)count;
}

#include "uart36.inc"
static unsigned usb_vendor_claimed1413(uint64_t token){
 for(unsigned i=0;i<SPACES142;++i){
  const private_space142 *other=spaces142[i];
  if(i!=active_space142&&other&&
     (uint32_t)other->usb_interface_device1413==(uint32_t)token&&
     device_space_installation_current1413(other))return 1;
 }
 return 0;
}

static int64_t usb_bulk_status1413(unsigned status){
 switch(status){
 case B_OK:return 0;
 case B_ABSENT:return -6;
 case B_DENIED:return -87;
 case B_UNSUPPORTED:return -50;
 case B_TIMEOUT:return -121;
 case USB_VENDOR_PENDING1413:return -997;
 case USB_VENDOR_CANCELLED1413:return -995;
 case USB_VENDOR_BUSY1413:return -170;
 default:return -1117;
 }
}

static int64_t usb_bulk_call1413(uint64_t device,uint64_t operation,uint64_t output,uint64_t length){
 usb_interface1413 snapshot;
 if(!(device&USB_VENDOR_TOKEN1413)||!usb_session_device1413(device,&snapshot))return -6;
 unsigned index=(unsigned)(device&127)-1;
 if(operation==W8_USB_INTERFACE_BULK_PIPES1413){
  w8_usb_bulk_pipes1413 pipes;
  if(!output||length!=sizeof(pipes))return -87;
  unsigned status=usb_vendor_pipes1413(index,snapshot.generation,&pipes);
  if(status)return usb_bulk_status1413(status);
  return user8(output,&pipes,sizeof(pipes),1)?-998:0;
 }
 if(operation==W8_USB_INTERFACE_BULK_CANCEL1413){
  if(output||length)return -87;
  unsigned completed=0;
  return usb_bulk_status1413(usb_vendor_async1413(index,snapshot.generation,operation,0,0,0,&completed));
 }
 w8_usb_bulk_request1413 request;
 if(!output||length!=sizeof(request))return -87;
 if(user8(output,&request,sizeof(request),0))return -998;
 if(!request.buffer||!request.length||request.length>W8_USB_BULK_MAX1413)return -87;
 unsigned input=!!(request.endpoint&128);
 if(!user_access142(request.buffer,request.length,input?2:1))return -998;
 uint8_t buffer[W8_USB_BULK_MAX1413];
 if(!input&&operation!=W8_USB_INTERFACE_BULK_POLL1413&&user8(request.buffer,buffer,request.length,0))return -998;
 unsigned transferred=0;
 unsigned status=operation==W8_USB_INTERFACE_BULK1413?
     usb_vendor_bulk1413(index,snapshot.generation,request.endpoint,buffer,request.length,&transferred):
     usb_vendor_async1413(index,snapshot.generation,operation,request.endpoint,buffer,request.length,&transferred);
 if(status)return usb_bulk_status1413(status);
 if(input&&transferred&&user8(request.buffer,buffer,transferred,1))return -998;
 return transferred;
}

static int64_t usb_link_call1413(uint64_t device,uint64_t operation,uint64_t output,uint64_t length){
 usb_interface1413 snapshot;
 if(!(device&USB_VENDOR_TOKEN1413)||!usb_session_device1413(device,&snapshot))return -6;
 unsigned query=operation==W8_USB_INTERFACE_LINK_STATE1413;
 if(query?(!output||length!=sizeof(uint32_t)):(output||length))return -87;
 unsigned state=0;
 unsigned status=usb_vendor_link1413((unsigned)(device&127)-1,snapshot.generation,(unsigned)operation,&state);
 if(status)return usb_bulk_status1413(status);
 return query&&user8(output,&state,sizeof(state),1)?-998:0;
}

static void usb_idle_rearm1413(private_space142 *space){
 space->usb_idle_deadline1413=space->usb_idle_timeout1413?
     m3_clock_microseconds()/1000+space->usb_idle_timeout1413+1:0;
}

static int64_t usb_idle_configure1413(private_space142 *space,uint64_t timeout,uint64_t unused){
 if(unused||timeout>UINT32_MAX)return -87;
 usb_interface1413 snapshot;
 uint64_t device=space->usb_interface_device1413;
 if(!(device&USB_VENDOR_TOKEN1413)||!usb_session_device1413(device,&snapshot))return -6;
 unsigned state=0;
 unsigned operation=timeout?W8_USB_INTERFACE_LINK_STATE1413:W8_USB_INTERFACE_RESUME1413;
 unsigned status=usb_vendor_link1413((unsigned)(device&127)-1,snapshot.generation,operation,&state);
 if(status)return usb_bulk_status1413(status);
 space->usb_idle_timeout1413=(unsigned)timeout;
 usb_idle_rearm1413(space);
 return 0;
}

static unsigned usb_idle_timers1413(uint64_t now){
 unsigned needed=0;
 for(unsigned i=0;i<SPACES142;++i){
  private_space142 *space=spaces142[i];
  if(!space||!space->usb_idle_deadline1413)continue;
  if(now<space->usb_idle_deadline1413){needed=1;continue;}
  space->usb_idle_deadline1413=0;
  if(!device_space_installation_current1413(space))continue;
  uint64_t device=space->usb_interface_device1413;
  unsigned index=(unsigned)(device&127)-1,generation=(unsigned)((device>>8)&0xffffffu),state=0;
  uint64_t flags;
  __asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
  unsigned status=usb_vendor_link1413(index,generation,W8_USB_INTERFACE_SUSPEND1413,&state);
  if(flags&512)__asm__ volatile("sti":::"memory");
  if(!status)serial_text("M1413_USB_IDLE_TIMEOUT_SUSPEND\n");
 }
 return needed;
}

static int64_t usb_drips_call1413(private_space142 *space,uint64_t operation,uint64_t mask,uint64_t clear){
 if((mask&~UINT64_C(63))||clear>1||
    (operation==W8_USB_INTERFACE_DIRECTED_SUSPEND1413&&(mask||clear)))return -87;
 if(mask&~(uint64_t)W8_USB_DRIPS_SKIP_DEVICE1413)return -50;
 usb_interface1413 snapshot;
 uint64_t device=space->usb_interface_device1413;
 if(!(device&USB_VENDOR_TOKEN1413)||!usb_session_device1413(device,&snapshot))return -6;
 unsigned state=0,index=(unsigned)(device&127)-1;
 unsigned status=usb_vendor_link1413(index,snapshot.generation,W8_USB_INTERFACE_LINK_STATE1413,&state);
 if(status)return usb_bulk_status1413(status);
 if(operation==W8_USB_INTERFACE_DRIPS_FLAGS1413){
  if(clear)space->usb_drips_flags1413&=~(unsigned)mask;
  else space->usb_drips_flags1413|=(unsigned)mask;
  return 0;
 }
 if(space->usb_drips_flags1413&W8_USB_DRIPS_SKIP_DEVICE1413)return -50;
 status=usb_vendor_link1413(index,snapshot.generation,W8_USB_INTERFACE_SUSPEND1413,&state);
 if(!status)space->usb_idle_deadline1413=0;
 return usb_bulk_status1413(status);
}

/* Persist issuance before publishing a handle. The counter belongs to the
 * installed volume so process exit, app removal and reboot cannot recycle it. */
static int64_t usb_reserve_session1413(void){
 const char directory[]="/Data/Windows/InstallGenerations";
 const char path[]="/Data/Windows/InstallGenerations/usb-sessions";
 const uint64_t base=UINT64_C(1)<<62;
 uint64_t session=base;
 const v6_entry *entry=find8(path);
 if(entry&&(entry->kind!=1||entry->size!=sizeof(session)||v6_verify(m6_volume(),path)||
            exact8(path,0,&session,sizeof(session))||session<=base||session>INT64_MAX))return -1117;
 if(session==INT64_MAX)return -8;
 ++session;
 if(protected_prepare143(directory)||v6_put(m6_volume(),path,sizeof(session),memory_source8,&session))
  return -1117;
 return (int64_t)session;
}

static int64_t usb_interface_call1413(uint64_t operation,uint64_t token,uint64_t output,
                                     uint64_t length){
 private_space142 *space=spaces142[active_space142];
 usb_interface1413 snapshot;
 uint64_t session=space->usb_interface_session1413;
 switch(operation){
 case W8_USB_INTERFACE_LIST_VENDOR1413:return usb_nodes36(token,output,length,1);
 case W8_USB_INTERFACE_INSTANCE_LIST36:return usb_nodes36(token,output,length,0);
 case W8_USB_INTERFACE_DRIPS_FLAGS1413:case W8_USB_INTERFACE_DIRECTED_SUSPEND1413:
  return session==token?usb_drips_call1413(space,operation,output,length):-6;
 case W8_USB_INTERFACE_IDLE_TIMEOUT1413:
  return session==token?usb_idle_configure1413(space,output,length):-6;
 case W8_USB_INTERFACE_LINK_STATE1413:case W8_USB_INTERFACE_SUSPEND1413:case W8_USB_INTERFACE_RESUME1413:{
  if(session!=token)return -6;
  int64_t result=usb_link_call1413(space->usb_interface_device1413,operation,output,length);
  if(!result&&operation==W8_USB_INTERFACE_RESUME1413)usb_idle_rearm1413(space);
  if(!result&&operation==W8_USB_INTERFACE_SUSPEND1413)space->usb_idle_deadline1413=0;
  return result;
 }
 case W8_USB_INTERFACE_DESCRIPTORS1413:{
  if(!output||length!=sizeof(w8_usb_descriptors1413))return -87;
  uint64_t device=space->usb_interface_device1413;
  if(session!=token||!(device&USB_VENDOR_TOKEN1413)||!usb_session_device1413(device,&snapshot))return -6;
  w8_usb_descriptors1413 descriptors;
  unsigned status=usb_vendor_descriptors1413((unsigned)(device&127)-1,snapshot.generation,&descriptors);
  if(status)return usb_bulk_status1413(status);
  return user8(output,&descriptors,sizeof(descriptors),1)?-998:0;
 }
 case W8_USB_INTERFACE_BULK_BEGIN1413:case W8_USB_INTERFACE_BULK_POLL1413:
 case W8_USB_INTERFACE_BULK_CANCEL1413:
 case W8_USB_INTERFACE_BULK_PIPES1413:case W8_USB_INTERFACE_BULK1413:{
  if(session!=token)return -6;
  if((operation==W8_USB_INTERFACE_BULK_POLL1413||operation==W8_USB_INTERFACE_BULK_CANCEL1413)&&
     !space->usb_transfer_pending1413)return -6;
  int64_t result=usb_bulk_call1413(space->usb_interface_device1413,operation,output,length);
  if(operation==W8_USB_INTERFACE_BULK_BEGIN1413&&result==-997)space->usb_transfer_pending1413=1;
  if((operation==W8_USB_INTERFACE_BULK_POLL1413&&result!=-997&&result!=-998&&result!=-87)||
     (operation==W8_USB_INTERFACE_BULK_CANCEL1413&&result!=-170&&result!=-87))
   space->usb_transfer_pending1413=0;
  if(operation==W8_USB_INTERFACE_BULK_BEGIN1413&&result==-997)space->usb_idle_deadline1413=0;
  if((result>=0&&operation==W8_USB_INTERFACE_BULK1413)||
     (result!=-997&&result!=-170&&operation==W8_USB_INTERFACE_BULK_POLL1413)||
     (result==-995&&operation==W8_USB_INTERFACE_BULK_CANCEL1413))usb_idle_rearm1413(space);
  return result;
 }
 case W8_USB_INTERFACE_OPEN1413:{
  if(output||length)return -87;
  if(!usb_session_device1413(token,&snapshot))return -6;
  if((space->usb_interface_device1413&&usb_session_device1413(space->usb_interface_device1413,&snapshot))||
     ((token&USB_VENDOR_TOKEN1413)&&usb_vendor_claimed1413(token)))return -170;
  int64_t fresh=usb_reserve_session1413();
  if(fresh<0)return fresh;
  space->usb_idle_timeout1413=0;
  space->usb_idle_deadline1413=0;
  space->usb_drips_flags1413=0;
  if(space->usb_transfer_pending1413)usb_abandon1413(space->usb_interface_device1413);
  space->usb_transfer_pending1413=0;
  space->usb_interface_device1413=token;
  space->usb_interface_session1413=(uint64_t)fresh;
  return fresh;
 }
 case W8_USB_INTERFACE_QUERY1413:{
  if(!output||length!=sizeof(w8_usb_interface1413))return -87;
  if(token!=session||!space->usb_interface_device1413||
     !usb_session_device1413(space->usb_interface_device1413,&snapshot))return -6;
  return user8(output,&snapshot.identity,sizeof(snapshot.identity),1)?-998:0;
 }
 case W8_USB_INTERFACE_CLOSE1413:
  if(output||length)return -87;
  if(token!=session||!space->usb_interface_device1413)return -6;
  if(space->usb_transfer_pending1413)usb_abandon1413(space->usb_interface_device1413);
  space->usb_transfer_pending1413=0;
  space->usb_idle_timeout1413=0;
  space->usb_idle_deadline1413=0;
  space->usb_drips_flags1413=0;
  space->usb_interface_device1413=0;
  space->usb_interface_session1413=0;
  return 0;
 case W8_USB_INTERFACE_CURRENT1413:
  if(token||output||length)return -87;
  return space->usb_interface_device1413&&
         usb_session_device1413(space->usb_interface_device1413,&snapshot)?(int64_t)session:0;
 default:return -87;
 }
}
static void bootstrap_record_path1412(char path[256],const char *root){
 copy8(path,root,256);
 path_append143(path,W8_BOOTSTRAP_RECORD1412,256);
}
unsigned w8_saved_bootstrap1412(const char *root,const char *user,w8_bootstrap_msi1412 *out){
 if(!out||!win_product_root147(root)||!user||!prefix8(user,"/Users"))return V6_INVALID;
 char path[256],owner[65],temporary[256],principal[33];
 bootstrap_record_path1412(path,root);
 const v6_entry *entry=find8(path);
 if(!entry)return V6_NOTFOUND;
 if(entry->kind!=1||entry->size!=sizeof(*out)||v6_verify(m6_volume(),path)||
    exact8(path,0,out,sizeof(*out))||!terminated142(out->source,sizeof(out->source)))return V6_INVALID;
 uint64_t generation;
 if(app_generation1410(root,0,&generation)||!generation||generation!=out->generation)return V6_NOTFOUND;
 hash_app_owner1412(owner,root+sizeof(WIN_PRODUCT_BASE147)-1,user,generation);
 if(memcmp(owner,out->owner,sizeof(owner)))return V6_NOTFOUND;
 protected_hash143(user,principal);
 copy8(temporary,root,sizeof(temporary));
 if(path_append143(temporary,"/.Engacer/Temp/",sizeof(temporary))||
    path_append143(temporary,principal,sizeof(temporary))||
    !prefix8(out->source,temporary)||equal8(out->source,temporary)||
    !out->source_bytes||out->source_bytes>WIN_MSI_SOURCE_MAX1412||
    out->property_bytes>sizeof(out->properties)||out->property_count>out->property_bytes)
  return V6_INVALID;
 uint8_t digest[32];
 if(hash_file8(out->source,out->source_bytes,digest)||memcmp(digest,out->digest,32))return V6_NOTFOUND;
 return V6_OK;
}

static unsigned save_bootstrap_msi1412(const private_space142 *space,const char *source,
                                        unsigned bytes,const win_msi_command1412 *command){
 char root[256],path[256];
 if(!app_owner_root1412(space,root)||!equal8(root,input8.product_root))return 5;
 w8_bootstrap_msi1412 record={0};
 record.generation=space->app_generation1410;
 record.source_bytes=bytes;
 copy8(record.source,source,sizeof(record.source));
 copy8(record.owner,space->named_owner1410,sizeof(record.owner));
 record.property_bytes=command->property_bytes;
 record.property_count=command->property_count;
 memcpy(record.properties,command->properties,command->property_bytes);
 unsigned status=hash_file8(source,bytes,record.digest);
 if(status)return status;
 w8_bootstrap_msi1412 previous;
 status=w8_saved_bootstrap1412(root,input8.user_root,&previous);
 if(!status)return !memcmp(&record,&previous,sizeof(record))?997:170;
 if(status!=V6_NOTFOUND)return 13;
 bootstrap_record_path1412(path,root);
 return v6_put(m6_volume(),path,sizeof(record),memory_source8,&record)?1117:997;
}
static void dependency_record_path1412(char path[256],const char *root){
 copy8(path,root,256);
 path_append143(path,W8_DEPENDENCY_RECORD1412,256);
}

static unsigned save_dependency_request1412(const private_space142 *space){
 if(!job142(group142[active_space142])->dependency1412.error||!space->app_generation1410||
    space->app_generation1410!=job142(group142[active_space142])->dependency_generation1412||
    !equal8(space->named_owner1410,job142(group142[active_space142])->dependency_owner1412))return V6_OK;
 char root[256];if(!app_owner_root1412(space,root))return V6_INVALID;
 const v6_entry *bundle=find8(root);
 if(!bundle||bundle->kind!=2)return V6_NOTFOUND;
 char path[256];dependency_record_path1412(path,root);
 const v6_entry *entry=find8(path);
 dependency_record1412 record={0};
 record.generation=space->app_generation1410;
 copy8(record.owner,space->named_owner1410,sizeof(record.owner));
 const w8_dependency_request1412 *requirement=&job142(group142[active_space142])->dependency1412;
 copy8(record.requirement.component,requirement->component,sizeof(record.requirement.component));
 record.requirement.machine=requirement->machine;
 record.requirement.error=requirement->error;
 memcpy(record.requirement.version,requirement->version,sizeof(record.requirement.version));
 dependency_record1412 previous;
 if(entry&&entry->kind==1&&entry->size==sizeof(previous)&&!v6_verify(m6_volume(),path)&&
    !exact8(path,0,&previous,sizeof(previous))&&previous.generation==record.generation&&
    !memcmp(previous.owner,record.owner,sizeof(record.owner))&&
    !memcmp(previous.requirement.component,record.requirement.component,sizeof(record.requirement.component))&&
    previous.requirement.machine==record.requirement.machine&&
    previous.requirement.error==record.requirement.error&&
    !memcmp(previous.requirement.version,record.requirement.version,sizeof(record.requirement.version)))return V6_OK;
 if(!entry){
  copy8(path,root,sizeof(path));
  path_append143(path,"/.Engacer",sizeof(path));
  unsigned status=protected_prepare143(path);
  if(status)return status;
  dependency_record_path1412(path,root);
 }
 return v6_put(m6_volume(),path,sizeof(record),memory_source8,&record);
}

unsigned w8_saved_dependency1412(const char *root,const char *user,w8_dependency_request1412 *out){
 if(!win_product_root147(root)||!user||!out||!prefix8(user,"/Users"))return V6_INVALID;
 char path[256];dependency_record_path1412(path,root);
 const v6_entry *entry=find8(path);
 if(!entry)return V6_NOTFOUND;
 uint64_t generation;
 unsigned status=app_generation1410(root,0,&generation);
 if(status)return status;
 if(!generation)return V6_NOTFOUND;
 dependency_record1412 record;
 if(entry->kind!=1||entry->size!=sizeof(record)||v6_verify(m6_volume(),path)||
    exact8(path,0,&record,sizeof(record))||record.owner[64]||
    !valid_dependency_request1412(&record.requirement))return V6_INVALID;
 char owner[65];hash_app_owner1412(owner,root+sizeof(WIN_PRODUCT_BASE147)-1,user,generation);
 if(record.generation!=generation||!equal8(owner,record.owner))return V6_NOTFOUND;
 *out=record.requirement;
 return V6_OK;
}
#endif
static unsigned prepare_space_tables1410(void){
 cr3_8=allocate8();uint64_t pdpt=allocate8();pd8=allocate8();
 if(!cr3_8||!pdpt||!pd8)return 1;
 uint64_t *top=(void*)(uintptr_t)cr3_8,*branches=(void*)(uintptr_t)pdpt;
 top[0]=pdpt|7;top[256]=kernel_stack_branch()|3;
 for(unsigned i=0;i<4;++i)branches[i]=kernel_pd(i)|3;
#ifdef ENGINE_M14
 if(spaces142[active_space142]->compat_x86){
  unsigned index=(unsigned)(W8_X86_BASE>>30);
  uint64_t *directory=(void*)(uintptr_t)pd8;
  memcpy(directory,(const void*)(uintptr_t)kernel_pd(index),4096);
  /* All remaining identity entries keep their supervisor-only PDEs. */
  for(unsigned i=0;i<512;++i)directory[i]&=~UINT64_C(4);
  memset(directory,0,(W8_X86_LIMIT-W8_X86_BASE)/UINT64_C(0x200000)*sizeof(*directory));
  branches[index]=pd8|7;
  return 0;
 }
#ifndef ENGINE_SETUP_MEDIA75
 /* Private KUSER_SHARED_DATA time fields. Keep adjacent identity mappings
  * supervisor-only. No writable or executable user alias of the clock. */
 const uint64_t *identity=(const void *)(uintptr_t)kernel_pd(1);
 if((identity[511]&~UINT64_C(0x60))!=(UINT64_C(0x7fe00000)|0x83|NX))return 1;
 uint64_t dir=allocate8(),tab=allocate8(),page=allocate8();
 if(!dir||!tab||!page)return 1;
 uint64_t *directory=(void *)(uintptr_t)dir,*table=(void *)(uintptr_t)tab;
 for(unsigned i=0;i<512;++i){
  directory[i]=identity[i]&~UINT64_C(4);
  table[i]=(UINT64_C(0x7fe00000)+4096u*i)|3|NX;
 }
 memset((void *)(uintptr_t)page,0,4096);
 table[480]=page|5|NX;
 directory[511]=tab|7;
 branches[1]=dir|7;
 spaces142[active_space142]->shared_clock_page=page;
#endif
#endif
 branches[4]=pd8|7;
 return 0;
}
#ifdef ENGINE_M14
/* Only a file inspection has a diagnostic trace. Normal child loading stays silent. */
#define PE32_TRACE20
static void pe32_field20(uint64_t n){serial_text(" ");serial_hex(n);}
static unsigned pe32_trace20(void){
 return input8.command==W8_INSPECT&&spaces142[active_space142]->compat_x86;
}
#include "pe32_1410.inc"
#include "pe32_apis1410.inc"
#include "pe32_args36.inc"
#include "pe32_thread21.inc"
#endif
static unsigned start_space142(unsigned command,const char*source,const char*root,const char*user,const char*arguments,unsigned slot,unsigned object,const w8_process_request*request,const private_space142*parent,unsigned compat_x86,const char *alias){
 /* Mode 2 is assigned only by start_setup_args36 for a staged, verified
  * i386 root. It must not propagate into ordinary children or services. */
 unsigned reviewed36=compat_x86==2;
 if(reviewed36&&(parent||request||slot||command!=W8_RUN||!alias))return V6_INVALID;
 compat_x86=!!compat_x86;
 if(parent){root=parent->input.product_root;user=parent->input.user_root;}
 if(slot>=SPACES142||spaces142[slot]||generation142>=0x3fffffu||command<1||command>W8_UPDATE1410||!source||!user||length8(source)>255||length8(user)>223||!prefix8(user,"/Users"))return V6_INVALID;
 active_space142=slot;if(allocate_space142(slot))goto failure;spaces142[slot]->object=object;memset(&info8,0,sizeof(info8));info8.peak_pages=metadata_pages142[slot];created_root8=0;memset(&input8,0,sizeof(input8));info8.state=1;info8.command=command;input8.magic=W8_MAGIC;input8.command=command;
 copy8(input8.source,source,256);copy8(input8.user_root,user,256);if(root)copy8(input8.product_root,root,256);if(arguments)copy8(input8.arguments,arguments,sizeof(input8.arguments));
 const char *initial_root="C:\\Program Files";
#ifndef ENGINE_M14
 if(command!=W8_PREVIEW)initial_root="C:\\Program Files\\7-Zip";
#endif
 copy8(input8.windows_root,alias?alias:initial_root,256);
#ifdef ENGINE_M14
 if(!request||!(request->flags&W8_DETACHED_PROCESS36))new_console36(slot);
#endif
 input8.process_id=process_objects142[object].pid;info8.job_id147=input8.process_id;if(request){copy8(input8.startup_command,request->command,1200);copy8(input8.startup_directory,request->directory,256);input8.startup_flags=request->flags;}
#ifdef ENGINE_M14
 spaces142[slot]->compat_x86=compat_x86;
 process_objects142[object].compat_x86=compat_x86;
 spaces142[slot]->install_authority147=parent?parent->install_authority147:(command==W8_INSTALL||command==W8_REMOVE);
 char component_owner[39];
 unsigned component=win_component_owner1412(root,component_owner,0);
 if(!win_product_root147(root)&&!component)goto failure;
 if(parent){
  if(!app_context_current1410(parent))goto failure;
  /* The caller's kernel space supplies both the path grant and object owner. */
  spaces142[slot]->app_generation1410=parent->app_generation1410;
  spaces142[slot]->app_admission1410=parent->app_admission1410;
  memcpy(spaces142[slot]->setup_id1412,parent->setup_id1412,sizeof(parent->setup_id1412));
  spaces142[slot]->setup_published1412=parent->setup_published1412;
  spaces142[slot]->background_service1411=parent->background_service1411;
  memcpy(spaces142[slot]->app_id1410,parent->app_id1410,sizeof(parent->app_id1410));
  memcpy(spaces142[slot]->named_owner1410,parent->named_owner1410,sizeof(parent->named_owner1410));
 }
#else
 if(compat_x86||!root||!equal8(root,"/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"))goto failure;
#endif
 if(prepare_transition8()||prepare_space_tables1410())goto failure;
 uint64_t start_ip=0,start_sp=W8_STACK_TOP-8,teb_address=W8_TEB;
 uint64_t stack_low=W8_STACK_LOW,stack_top=W8_STACK_TOP;
 unsigned code_selector=0x1b;
#ifdef ENGINE_M14
 if(compat_x86){
  if(!parent){
   if(command!=W8_RUN||!arguments)goto failure;
   /* A reviewed setup has a source in the caller's profile. Never grant
    * its source directory as the product root. */
   char profile[512];
   const char *base=root;
   if(!alias){
    path_context143 ctx={.user=user};
    if(path_user_alias143(&ctx,profile,sizeof(profile)))goto failure;
    alias=profile;
    base=user;
   }
   if(!prefix8(source,base)||source[length8(base)]!='/')goto failure;
   const char *relative=source+length8(base);
   unsigned n=length8(alias),tail=length8(relative);
   if(n+tail+length8(arguments)+4>sizeof(input8.startup_command))goto failure;
   char *line=input8.startup_command;
   line[0]='"';memcpy(line+1,alias,n);++n;
   for(unsigned j=0;j<tail;++j)line[n++]=relative[j]=='/'?'\\':relative[j];
   line[n++]='"';
   if(*arguments)line[n++]=' ';
   copy8(line+n,arguments,sizeof(input8.startup_command)-n);
  }
  if(pe32_start1410(source,&start_ip,&start_sp,reviewed36)||args_init36())goto failure;
  if(!parent){serial_text("PE32_APP path=");serial_text(source);serial_text(" pid=");serial_hex(input8.process_id);serial_text("\n");}
  teb_address=PE32_TEB1410;stack_top=PE32_STACK1410;
  stack_low=PE32_STACK1410-PE32_STACK_BYTES1410;code_selector=0x3b;
 }else
#endif
 {
 elf_header header;if(v6_verify(m6_volume(),"/System/Windows/runtime8.elf")||exact8("/System/Windows/runtime8.elf",0,&header,sizeof(header))||memcmp(header.ident,"\177ELF\2\1\1",7)||header.machine!=62||header.type!=2||header.phnum>8||header.phentsize!=56)goto failure;
 unsigned executable=0;for(unsigned i=0;i<header.phnum;++i){elf_segment s;if(exact8("/System/Windows/runtime8.elf",header.phoff+i*56,&s,sizeof(s)))goto failure;if(s.type!=1||!s.memsz)continue;
  if(s.vaddr<W8_BASE||s.vaddr>=W8_RUNTIME_LIMIT||s.memsz>W8_RUNTIME_LIMIT-s.vaddr||s.filesz>s.memsz||(s.vaddr&4095)||s.flags>6||(s.flags&3)==3)goto failure;
  unsigned pages=(unsigned)((s.memsz+4095)/4096);if(map8(s.vaddr,(uint64_t)pages*4096,3))goto failure;
  for(unsigned p=0;p<pages;++p){unsigned n=s.filesz>(uint64_t)p*4096?(unsigned)(s.filesz-(uint64_t)p*4096):0;if(n>4096)n=4096;uint64_t*leaf=pte8(s.vaddr+(uint64_t)p*4096,0);if(n&&exact8("/System/Windows/runtime8.elf",s.offset+(uint64_t)p*4096,(void*)(uintptr_t)(*leaf&UINT64_C(0x000ffffffffff000)),n))goto failure;*leaf=(*leaf&UINT64_C(0x000ffffffffff000))|5|((s.flags&2)?2:0)|((s.flags&1)?0:NX);}
  if((s.flags&1)&&header.entry>=s.vaddr&&header.entry<s.vaddr+s.filesz)executable=1;
 }
 if(!executable||map8(W8_MAILBOX,4096,3)||map8(W8_STACK_TOP-16384,16384,3)||map8(W8_TEB,8192,3)||map8(W8_PEB,4096,3))goto failure;
 if(user8(W8_MAILBOX,&input8,sizeof(input8),1))goto failure;
 uint64_t self=W8_TEB,stack=W8_STACK_TOP,limit=W8_STACK_TOP-16384,pid=input8.process_id;if(user8(W8_TEB+0x40,&pid,8,1)||user8(W8_TEB+0x30,&self,8,1)||user8(W8_TEB+8,&stack,8,1)||user8(W8_TEB+16,&limit,8,1))goto failure;
 uint64_t peb=W8_PEB;
 /* NT relative time in 100 ns units, shared by the process's AMD64 TEBs. */
 int64_t critical_timeout=-INT64_C(25920000000000);
 /* Public prefix of RTL_USER_PROCESS_PARAMETERS, private to this process. */
 uint64_t parameters=peb+0x800;
 uint32_t parameter_header[4]={sizeof(parameter_header),sizeof(parameter_header),1,0};
 if(user8(parameters,parameter_header,sizeof(parameter_header),1)||
    user8(peb+0x20,&parameters,sizeof(parameters),1))goto failure;
 if(user8(W8_TEB+0x60,&peb,sizeof(peb),1)||
#ifdef ENGINE_M14
    peb_version36(W8_PEB+0x118)||
#endif
    user8(W8_PEB+0xc0,&critical_timeout,sizeof(critical_timeout),1))goto failure;
 start_ip=header.entry;
 }
 memset(&context8,0,sizeof(context8));context8.cs=code_selector;context8.ss=0x23;
 context8.rflags=0x202;context8.rip=start_ip;context8.rsp=start_sp;entry8=start_ip;
 memset(fx8,0,sizeof(fx8));*(uint16_t*)fx8=0x27f;*(uint32_t*)(fx8+24)=0x1f80;cancel8=0;

 threads142[0].state=request&&(request->flags&4)?T142_SUSPENDED:T142_READY;threads142[0].generation=++generation142;
 threads142[0].created_time=now8();
 threads142[0].teb=teb_address;threads142[0].low=stack_low;threads142[0].top=stack_top;threads142[0].committed_stack_low=stack_top-16384;
 current142=cursor142=0;save_thread142();
#ifdef ENGINE_M14
 if(compat_x86){
  uint32_t tid=(uint32_t)thread_token142(0);
  threads142[0].committed_stack_low=stack_low;
  if(user8(teb_address+0x24,&tid,4,1))goto failure;
 }
#endif
 if(!compat_x86){uint64_t id=thread_token142(0);if(user8(W8_TEB+0x48,&id,8,1))goto failure;}
#ifdef ENGINE_M14
 if(!parent){
  private_space142 *space=spaces142[slot];
  char owner[256];const char *app_root=root;
  if(component){
   if(!win_product_make147(owner,sizeof(owner),component_owner))goto failure;
   app_root=owner;
  }
  if(app_generation1410(app_root,command==W8_INSTALL&&!component,&space->app_generation1410)||
     (component&&!space->app_generation1410))goto failure;
  init_app_owner1410(space,app_root,user);
  space->app_admission1410=command;
 }
#endif
 process_objects142[object].live=1;process_objects142[object].slot=slot;process_objects142[object].primary_id=(unsigned)thread_token142(0);
 usage_snapshot("created");
 serial_text(slot?"M142_CHILD_CREATED command=":"M8_CPL3_CREATED command=");serial_hex(command);serial_text(" pid=");serial_hex(input8.process_id);serial_text("\n");return 0;
 failure:release8();if(!slot){root_info142->state=3;root_info142->status=1;copy8(root_info142->message,"The protected Windows runtime could not be loaded.",sizeof(root_info142->message));++root_info142->revision;}return V6_INVALID;
}
#ifdef ENGINE_M14
#include "pipe147.inc"
#endif
#ifdef ENGINE_M14
static void sync_inherit1411(unsigned caller,unsigned target);
#endif
static unsigned foreground_space1411(unsigned slot){
 if(!spaces142[slot])return 0;
#ifdef ENGINE_M14
 return !spaces142[slot]->background_service1411;
#else
 return 1;
#endif
}
unsigned w8_tasks_alive(void){
 for(unsigned i=0;i<SPACES142;++i)if(spaces142[i])return 1;
 return 0;
}
#ifdef ENGINE_M14
static unsigned advance_framework_chain1412(unsigned);
static void cancel_framework_chain1412(void);
#endif
static unsigned group_live142(unsigned g){
 for(unsigned i=0;i<SPACES142;++i)if(foreground_space1411(i)&&group142[i]==g)return 1;
 return 0;
}
#include "process142.inc"
#ifdef ENGINE_M14
#include "pe32_inspect20.inc"
#define W8_NAMED_OWNER (spaces142[active_space142]->named_owner1410)
#endif
/* User APCs remain queued while the scheduler thread is in a critical region. */
static unsigned user_apc_ready1413(const thread142 *thread){
#ifdef ENGINE_M14
 if(thread->driver_spin_count1413||thread->driver_fast_mutex_depth1413)return 0;
#endif
 return !thread->critical_region_depth&&thread->apc_count;
}
#ifdef ENGINE_M14
/* The private Windows scheduler is single-CPU. Requests and timer
   decisions use the same serialized kernel thread state. */
static int64_t driver_spin_call1413(uint64_t operation,uint64_t address,uint64_t saved){
 thread142 *thread=threads142+current142;
 unsigned count=thread->driver_spin_count1413;
 unsigned base_level=thread->driver_fast_mutex_depth1413?1:0;
 if(operation==W8_SPIN_LEVEL1413)return address||saved?-87:count?2:base_level;
 if(operation==W8_FAST_MUTEX_ENTER1413||operation==W8_FAST_MUTEX_LEAVE1413){
  if(address||saved||count)return -87;
  if(operation==W8_FAST_MUTEX_ENTER1413){
   if(thread->driver_fast_mutex_depth1413==UINT32_MAX)return -1816;
   ++thread->driver_fast_mutex_depth1413;
  }else{
   if(!thread->driver_fast_mutex_depth1413)return -87;
   if(!--thread->driver_fast_mutex_depth1413)dispatch_kernel_apcs1413(thread);
  }
  return 0;
 }
 if(operation>=W8_SPIN_SHARED_ACQUIRE1413&&operation<=W8_SPIN_EXCLUSIVE_RELEASE1413){
  uint32_t value=0;
  if(!address||(address&3u)||!user_access142(address,sizeof(value),3)||
     user8(address,&value,sizeof(value),0))return -998;
  unsigned prior=count?2:base_level;
  unsigned shared=operation<=W8_SPIN_SHARED_RELEASE1413;
  unsigned acquire=operation==W8_SPIN_SHARED_ACQUIRE1413||operation==W8_SPIN_EXCLUSIVE_ACQUIRE1413;
  uint64_t tracked=address|(shared?1u:2u);
  uint32_t locked=shared?1u:UINT32_C(0x80000000);
  if(acquire){
   if(saved>1||(saved&&prior!=2)||value||count==DRIVER_SPIN_DEPTH1413)return -87;
   if(user8(address,&locked,sizeof(locked),1))return -998;
   thread->driver_spins1413[count]=tracked;
   thread->driver_spin_count1413=count+1;
   if(!count)thread->driver_spin_ticks1413=0;
   return prior;
  }
  if(!count||thread->driver_spins1413[count-1]!=tracked||value!=locked||
     saved!=(count==1?base_level:2u))return -87;
  value=0;
  if(user8(address,&value,sizeof(value),1))return -998;
  thread->driver_spins1413[count-1]=0;
  thread->driver_spin_count1413=count-1;
  if(count==1)dispatch_kernel_apcs1413(thread);
  return 0;
 }
 if(!address||(address&7u))return -87;
 if(!user_range8(address,sizeof(uint64_t)))return -998;
 uint64_t *page=pte8(address,0);
 if(!page||(*page&7u)!=7u)return -998;
 uint64_t value=0;
 if(operation==W8_SPIN_INITIALIZE1413){
  if(saved||count)return -87;
  return user8(address,&value,sizeof(value),1)?-998:0;
 }
 if(user8(address,&value,sizeof(value),0))return -998;
 uint64_t owner=thread_token142(current142);
 if(operation==W8_SPIN_ACQUIRE1413){
  if(saved||value||count==DRIVER_SPIN_DEPTH1413)return -87;
  if(user8(address,&owner,sizeof(owner),1))return -998;
  thread->driver_spins1413[count]=address;
  thread->driver_spin_count1413=count+1;
  if(!count)thread->driver_spin_ticks1413=0;
  return count?2:base_level;
 }
 if(operation!=W8_SPIN_RELEASE1413||!count||thread->driver_spins1413[count-1]!=address||
    value!=owner||saved!=(count==1?base_level:2u))return -87;
 value=0;
 if(user8(address,&value,sizeof(value),1))return -998;
 thread->driver_spins1413[count-1]=0;
 thread->driver_spin_count1413=count-1;
 if(count==1)dispatch_kernel_apcs1413(thread);
 return 0;
}

static int64_t critical_region1413(thread142 *thread,unsigned leave){
 if(leave){
  if(!thread->critical_region_depth)return -87;
  --thread->critical_region_depth;
 }else{
  if(thread->critical_region_depth==UINT32_MAX)return -1816;
  ++thread->critical_region_depth;
 }
 return 0;
}
#endif
#include "sync142.inc"
#ifdef ENGINE_M14
#include "mapping146.inc"
#endif
#ifdef ENGINE_M14
/* The desktop Windows subsystem has no paging file, pageable kernel pool
 * or standby cache. Report pages from the managed allocator, including
 * commitments that have not yet faulted in. Count live kernel grants. */
typedef struct {
 uint32_t size,padding;
 uint64_t commit,limit,peak,physical,available,cache,kernel,paged,nonpaged,page_size;
 uint32_t handles,processes,threads,end;
} performance36;
_Static_assert(sizeof(performance36)==104,"AMD64 PERFORMANCE_INFORMATION");
static int64_t performance_info36(uint64_t address,uint64_t capacity){
 if(capacity<sizeof(performance36))return -122;
 if(!user_access142(address,sizeof(performance36),2))return -998;
 page_stats stats=pages_stats();
 performance36 info={.size=sizeof(performance36),.physical=stats.total_pages,
  .available=stats.total_pages-stats.current_pages,.limit=stats.total_pages,.page_size=4096};
 info.commit=charged_pages36(stats);info.peak=commit_peak36;
 uint64_t resident=0;
 for(unsigned i=0;i<SPACES142;i++){
  private_space142*s=spaces142[i];
  if(!s||!process_objects142[s->object].live)continue;
  info.processes++;resident+=s->resident_pages;
  for(unsigned j=0;j<THREADS142;j++){
   thread142*t=s->threads+j;
   if(t->state&&t->state!=T142_EXITED)info.threads++;
   if(j&&t->state&&!t->closed)info.handles++;
  }
  for(unsigned j=0;j<16;j++)info.handles+=s->thread_duplicates1411[j]!=0;
  for(unsigned j=0;j<32;j++){
   info.handles+=!!s->files[j].live+!!s->handles[j].live+!!s->registry_handles[j].live;
   info.handles+=!!s->profile_tokens36[j].handle+!!s->events24[j];
   if(pipe_processes147[i])info.handles+=pipe_processes147[i]->caps[j].handle!=0;
  }
  for(unsigned j=0;j<64;j++){
   info.handles+=!!s->sync_handles[j].live;
   if(mapping_processes146[i])info.handles+=!!mapping_processes146[i]->handles[j].live;
  }
 }
 if(uart36.handle)info.handles++;
 if(resident>stats.current_pages)return -13;
 info.nonpaged=stats.current_pages-resident;
 info.kernel=info.nonpaged+info.paged;
 return user8(address,&info,sizeof(info),1)?-998:0;
}
#endif
unsigned w8_pending(void){for(unsigned i=0;i<SPACES142;++i)if(foreground_space1411(i))return 1;return 0;}
unsigned w8_runnable(void){
 refresh_sync_waits142();unsigned runnable=0,needed=sync_deadline_needed142();uint64_t now=m3_clock_ticks()*10;
#ifdef ENGINE_M14
 needed|=usb_idle_timers1413(m3_clock_microseconds()/1000);
#endif
 for(unsigned p=0;p<SPACES142;++p)if(spaces142[p])for(unsigned i=0;i<THREADS142;++i){thread142*t=spaces142[p]->threads+i;if(t->state==T142_READY)runnable=1;
#ifdef ENGINE_M14
  if(waiting_kernel_apc1413(t))runnable=1;
#endif
  if((t->state==T142_SLEEP||t->state==T142_PARK||t->state==T24_WAIT||t->state==T144_GUI)&&t->deadline!=UINT64_MAX){needed=1;if(now>=t->deadline)runnable=1;}}
 timer_needed142=needed;timer_claim142(1,needed);return runnable;
}
unsigned w8_clock_event142(void){return timer_needed142;}
const w8_info *w8_current(void){return job142(selected142);}
static uint64_t thread_cycles1411(void){
 uint32_t high,low;
 __asm__ volatile("lfence; rdtsc":"=a"(low),"=d"(high)::"memory");
 return ((uint64_t)high<<32)|low;
}
static uint64_t thread_enter_cycles1411;
static unsigned apc_trace_count1411;
static void trace_apc1411(const char *operation,unsigned slot){
 if(apc_trace_count1411>=32)return;
 ++apc_trace_count1411;
 const thread142 *thread=threads142+slot;
 serial_text("M1411_APC ");serial_text(operation);
 serial_text(" pid=");serial_hex(input8.process_id);
 serial_text(" tid=");serial_hex(thread_token142(slot));
 serial_text(" state=");serial_hex(thread->state);
 serial_text(" alertable=");serial_hex(thread->alertable);
 serial_text(" queued=");serial_hex(thread->apc_count);
 serial_text(" rip=");serial_hex(thread->frame.rip);
 serial_text("\n");
}
void w8_pump(void){
 uint64_t flags;__asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
#ifdef ENGINE_M14
 dispatch_waiting_kernel_apc1413();
#endif
 if(!choose_space142()){if(flags&512)__asm__ volatile("sti":::"memory");return;}
 __asm__ volatile("movq %%cr3,%0":"=r"(w8_kernel_cr3));
#ifdef ENGINE_M14
 dispatch_kernel_apcs1413(threads142+current142);
#endif
 uint32_t lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xc0000101u));old_gs8=((uint64_t)hi<<32)|lo;__asm__ volatile("wrmsr"::"a"((uint32_t)threads142[current142].teb),"d"((uint32_t)(threads142[current142].teb>>32)),"c"(0xc0000101u));
 pic8=in8(0x21);out8(0x21,pic8&~1u);interrupts_set_kernel_stack(TRAP8+16384);quantum8=0;w8_active=1;
#if defined(ENGINE_M14) && !defined(ENGINE_SETUP_MEDIA75)
 uint32_t *clock_page=(void *)(uintptr_t)spaces142[active_space142]->shared_clock_page;
 if(clock_page){
  /* Refresh before every dispatch while all threads in this space are stopped. */
  uint64_t elapsed=m3_clock_microseconds()*10,utc=now8();
  clock_page[2]=(uint32_t)elapsed;
  clock_page[3]=clock_page[4]=(uint32_t)(elapsed>>32);
  clock_page[5]=(uint32_t)utc;
  clock_page[6]=clock_page[7]=(uint32_t)(utc>>32);
 }
#endif
 uint64_t started=m3_clock_ticks();
#ifdef ENGINE_M14
 fs_state21 saved_fs={0};
 unsigned i386=spaces142[active_space142]->compat_x86;
 if(i386)enter_fs21(&saved_fs,(uint32_t)threads142[current142].teb);
#endif
 thread_enter_cycles1411=thread_cycles1411();
 __asm__ volatile("fxrstor64 %0"::"m"(fx8):"memory");w8_enter(&context8,cr3_8);__asm__ volatile("fxsave64 %0":"=m"(fx8)::"memory");save_thread142();
#ifdef ENGINE_M14
 if(i386)leave_fs21(&saved_fs);
#endif
 uint64_t slice_cycles36=thread_cycles1411()-thread_enter_cycles1411;
 threads142[current142].scheduled_cycles+=slice_cycles36;
#ifdef ENGINE_M14
 /* Charge each completed dispatch once. Thread slots may be reused. */
 spaces142[active_space142]->scheduled_cycles36+=slice_cycles36;
#endif
 threads142[current142].scheduled_ticks+=m3_clock_ticks()-started;
 __asm__ volatile("wrmsr"::"a"((uint32_t)old_gs8),"d"((uint32_t)(old_gs8>>32)),"c"(0xc0000101u));out8(0x21,pic8);interrupts_set_kernel_stack(KERNEL_STACK_TOP);if(flags&512)__asm__ volatile("sti":::"memory");
 ++info8.quanta;
 if(active_space142&&!leader142[active_space142]&&foreground_space1411(active_space142)&&group142[active_space142]<JOBS142)
  ++job142(group142[active_space142])->quanta;
 peak8();
 if(info8.state!=1){
  unsigned code=info8.status,slot=active_space142;
#ifdef ENGINE_M14
  if(code&&leader142[slot]&&input8.command==W8_RUN&&save_dependency_request1412(spaces142[slot]))
   output8("Could not save the dependency request.\n",sizeof("Could not save the dependency request.\n")-1);
  if(!code&&leader142[slot]&&input8.command==W8_RUN&&
     spaces142[slot]->dependency_resolution1412==DEPENDENCY_MATCHED1412&&
     !job142(group142[active_space142])->dependency1412.error){
   char root[256],path[256];
   if(app_owner_root1412(spaces142[slot],root)){
    dependency_record_path1412(path,root);
    if(find8(path)&&v6_remove(m6_volume(),path))
    output8("Could not clear the resolved dependency request.\n",sizeof("Could not clear the resolved dependency request.\n")-1);
   }
  }
  if(code&&maintenance_authority1410()&&rollback8()){
   copy8(info8.message,"Maintenance stopped. Temporary files remain; retry maintenance to clear them.",
         sizeof(info8.message));
  }
#endif
  if(info8.status&&created_root8){unsigned cleanup=rollback8();copy8(info8.message,cleanup==2?"Installation stopped. Its transaction was kept; choose Recover / remove.":cleanup==3?"The recovery record needs inspection. Files were kept; no automatic rollback was performed.":cleanup?"Installation stopped and cleanup was interrupted; use Recover / remove.":"Installation stopped. Its new files were removed. Restore resources, then choose Install again.",sizeof(info8.message));}end_space142(slot,code);}

}

#include <engine/network/clock.h>
#ifdef ENGINE_M14
/* One worker CPU serializes this shared wall-clock anchor across app lifetimes. */
static uint64_t utc_filetime148,utc_microseconds148;
static uint64_t now8(void){
 if(!utc_filetime148){uint64_t began=m3_clock_microseconds();clock7_time t;
  for(unsigned attempt=0;attempt<64;++attempt){
   if(!clock7_read(&t)&&t.days>=584754){utc_filetime148=(((uint64_t)t.days-584754)*86400+t.seconds)*UINT64_C(10000000);utc_microseconds148=m3_clock_microseconds();break;}
   if(m3_clock_microseconds()-began>=5000)break;__asm__ volatile("pause");
  }
  if(!utc_filetime148)return 0;
 }
 uint64_t current=m3_clock_microseconds();if(current<utc_microseconds148)return 0;uint64_t elapsed=current-utc_microseconds148;
 if(elapsed>(UINT64_MAX-utc_filetime148)/10)return 0;return utc_filetime148+elapsed*10;
}
#else
static uint64_t now8(void){clock7_time t;if(clock7_read(&t)||t.days<584754)return 0;return (((uint64_t)t.days-584754)*86400+t.seconds)*UINT64_C(10000000);}
#endif
static unsigned information8(const v6_entry*entry,w8_file_info*out){
 memset(out,0,sizeof(*out));out->size=entry->size;out->crc=entry->crc;out->kind=entry->kind;out->identity=(uint64_t)(entry-m6_volume()->entries)+1;
 file_metadata143 metadata;unsigned object=file_object_slot143(entry->path),error=0;if(object<FILE_OBJECTS143){metadata=file_objects143[object]->metadata;out->size=file_objects143[object]->size;}else error=metadata_load143(entry->path,entry->kind,&metadata);if(error)return error;
 out->attributes=metadata.attributes;memcpy(out->time,metadata.times,sizeof(out->time));
 const char*name=entry->path;for(unsigned i=0;entry->path[i];++i)if(entry->path[i]=='/')name=entry->path+i+1;copy8(out->name,name,256);return 0;
}
#ifdef ENGINE_M14
/* The current compatibility identity is an interactive standard account.
 * An installed application never inherits an administrative group. */
static int64_t profile_groups36(void){
 const v6_entry *owner=find8(input8.user_root);
 if(!owner||owner->kind!=2)return -1008;
 return W8_SECURITY_AUTHENTICATED148|W8_SECURITY_USERS148|W8_SECURITY_INTERACTIVE148;
}
static void profile_sid1411(uint8_t sid[W8_PROFILE_SID_BYTES1411]){
 static const uint8_t header[]={1,5,0,0,0,0,0,5,21,0,0,0};
 uint8_t digest[32];
 engine_sha256(input8.user_root,length8(input8.user_root),digest);
 memcpy(sid,header,sizeof(header));
 memcpy(sid+sizeof(header),digest,W8_PROFILE_SID_BYTES1411-sizeof(header));
}
#endif
#include "registry143.inc"
#ifdef ENGINE_M14
#include "autostart162.inc"
#endif
#ifdef ENGINE_M14
static void registry_bundle_removed1410(const char *path){
 for(unsigned i=0;i<REGISTRY_KEYS143;++i){
  registry_object143 *object=registry_objects143[i];
  if(object&&prefix8(object->directory,path))object->deleted=1;
 }
}
#include "exe-broker148.inc"
#include "migration1410.inc"
#endif
static void free_owned8(uint64_t page){
#ifdef ENGINE_M14
 whp1413_release_page(page);
#endif
 if((page&4095)||(page>>12)>=OWN8)return;
 unsigned frame=(unsigned)(page>>12);
 uint64_t mask=UINT64_C(1)<<(frame%64);
 if(owned8[frame/64]&mask){
  owned8[frame/64]&=~mask;
  --count8;page_free(page);
 }
}
#include "exception142.inc"
#ifdef ENGINE_M14
#include "thread-context1411.inc"
#endif
#include "vm-query1411.inc"
#include "write-watch1411.inc"
static int64_t virtual_lock1411(uint64_t base,uint64_t bytes,unsigned unlock){
 if(!bytes||bytes>32*1024*1024||!user_range8(base,bytes))return -87;
 uint64_t first=base&~UINT64_C(4095),end=(base+bytes+4095)&~UINT64_C(4095);
 for(uint64_t page=first;page<end;page+=4096){
  const uint64_t *pte=pte8(page,0);
  if(!pte||!(*pte&1))return -487;
  if(unlock&&!(*pte&PAGE_LOCKED1411))return -158;
 }
 /* Committed guest pages already remain resident until their mapping is freed. */
 for(uint64_t page=first;page<end;page+=4096){
  uint64_t *pte=pte8(page,0);
  if(unlock)*pte&=~PAGE_LOCKED1411;
  else *pte|=PAGE_LOCKED1411;
 }
 return 0;
}
#ifdef ENGINE_M14
static unsigned mdl_range_pinned1413(uint64_t address,uint64_t bytes){
 const private_space142 *space=spaces142[active_space142];
 for(unsigned i=0;i<16;++i){
  if(!space->mdl_pins1413[i].token)continue;
  uint64_t first=space->mdl_pins1413[i].address,last=first+space->mdl_pins1413[i].bytes;
  if(address<last&&first<address+bytes)return 1;
 }
 return 0;
}

static int64_t mdl_view_map1413(uint64_t token,uint64_t source,uint64_t bytes,uint64_t readonly){
 private_space142 *space=spaces142[active_space142];
 if(!token||token>UINT32_MAX||!bytes||bytes>W8_MDL_MAX_BYTES1413||readonly>1||
    !user_range8(source,bytes))return -87;
 unsigned pin=0,slot=0;
 while(pin<16&&space->mdl_pins1413[pin].token!=token)++pin;
 if(pin==16)return -6;
 uint64_t first=source&~UINT64_C(4095),offset=source-first;
 uint64_t span=(offset+bytes+4095u)&~UINT64_C(4095);
 uint64_t start=space->mdl_pins1413[pin].address;
 if(first<start||first+span>start+space->mdl_pins1413[pin].bytes)return -87;
 while(slot<8&&space->mdl_views1413[slot].pin)++slot;
 if(slot==8)return -8;
 uint64_t target=MDL_VIEW_BASE1413+slot*MDL_VIEW_STRIDE1413;
 for(uint64_t at=0;at<span;at+=4096){
  const uint64_t *origin=pte8(first+at,0);
  uint64_t *entry=pte8(target+at,1);
  if(!origin||!(*origin&1)||!entry||*entry)return -8;
 }
 for(uint64_t at=0;at<span;at+=4096){
  uint64_t origin=*pte8(first+at,0);
  *pte8(target+at,0)=(origin&UINT64_C(0x000ffffffffff000))|NX|MAP_SHARED146|5|
                   (readonly?0:origin&2);
  __asm__ volatile("invlpg (%0)"::"r"(target+at):"memory");
 }
 space->mdl_views1413[slot].address=target+offset;
 space->mdl_views1413[slot].bytes=span;
 space->mdl_views1413[slot].pin=(uint32_t)token;
 return (int64_t)(target+offset);
}

static int64_t mdl_view_unmap1413(uint64_t address){
 private_space142 *space=spaces142[active_space142];
 for(unsigned slot=0;slot<8;++slot){
  if(!space->mdl_views1413[slot].pin||space->mdl_views1413[slot].address!=address)continue;
  uint64_t base=address&~UINT64_C(4095);
  for(uint64_t at=base;at<base+space->mdl_views1413[slot].bytes;at+=4096){
   *pte8(at,0)=0;
   __asm__ volatile("invlpg (%0)"::"r"(at):"memory");
  }
  space->mdl_views1413[slot].pin=0;
  return 0;
 }
 return -6;
}

static int64_t mdl_pin_call1413(uint64_t operation,uint64_t address,uint64_t bytes,uint64_t write){
 private_space142 *space=spaces142[active_space142];
 if(operation==W8_MDL_UNPIN1413){
  for(unsigned i=0;i<8;++i)
   if(space->mdl_views1413[i].pin&&space->mdl_views1413[i].pin==address)return -5;
  if(!address||address>UINT32_MAX||bytes||write)return -87;
  for(unsigned i=0;i<16;++i)if(space->mdl_pins1413[i].token==address){
   space->mdl_pins1413[i].token=0;
   return 0;
  }
  return -6;
 }
 if(operation!=W8_MDL_PIN1413||address<W8_HEAP||write>1||
    !bytes||bytes>W8_MDL_MAX_BYTES1413||!user_range8(address,bytes))return -87;
 unsigned slot=0;
 while(slot<16&&space->mdl_pins1413[slot].token)++slot;
 if(slot==16||space->mdl_pin_serial1413==UINT32_MAX)return -8;
 uint64_t first=address&~UINT64_C(4095),last=(address+bytes+4095)&~UINT64_C(4095);
 for(uint64_t at=first;at<last;at+=4096){
  uint64_t *pte=pte8(at,0);
  if(!pte||!(*pte&(1|RESERVED141))||(*pte&(MAP_SHARED146|PAGE_UNCOMMITTED1411))||
     !(*pte&NX)||(write&&!(*pte&2)))return -998;
 }
 for(uint64_t at=first;at<last;at+=4096){
  uint64_t *pte=pte8(at,0);
  if(!(*pte&1)&&commit141(at,(unsigned)write,0))return -8;
 }
 space->mdl_pins1413[slot].address=first;
 space->mdl_pins1413[slot].bytes=last-first;
 space->mdl_pins1413[slot].token=++space->mdl_pin_serial1413;
 return space->mdl_pins1413[slot].token;
}

#include "dependency-library1412.inc"
static w8_framework_review1412 framework_review1412;
static unsigned framework_review_job1412;
unsigned w8_has_framework_review1412(unsigned job){
 return job&&root_info142->job_id147==job&&root_info142->state==2&&
        framework_review_job1412==job&&framework_review1412.count;
}
static struct {
 w8_install_target1412 owner;
 w8_framework_review1412 review;
 char source[256],code[39];
 unsigned step,live,standalone;
 uint32_t missing_before;
} framework_chain1412;

typedef struct {
 uint64_t generation;
 uint8_t graph_digest[32];
} framework_pending_app1412;

static void framework_pending_path1412(char path[256],const char *root){
 copy8(path,"/Data/Windows/InstallGenerations/",256);
 path_append143(path,root+sizeof(WIN_PRODUCT_BASE147)-1,256);
 path_append143(path,".msix",256);
}

typedef struct {
 uint64_t generation;
 unsigned count;
 char codes[W8_FRAMEWORK_GRAPH_LIMIT1412+1][39];
} framework_rollback1412;

static void framework_rollback_path1412(char path[256],const char *root){
 framework_pending_path1412(path,root);
 copy8(path+length8(path)-sizeof(".msix")+1,".chain",sizeof(".chain"));
}

static unsigned rollback_framework_record1412(const char *root,const char *journal){
 framework_rollback1412 record;
 const v6_entry *entry=find8(journal);
 if(!entry)return V6_OK;
 if(entry->kind!=1||entry->size!=sizeof(record)||v6_verify(m6_volume(),journal)||
    exact8(journal,0,&record,sizeof(record))||record.count>W8_FRAMEWORK_GRAPH_LIMIT1412+1)return V6_INVALID;
 uint64_t generation;
 if(app_generation1410(root,0,&generation)||generation!=record.generation)return V6_NOTFOUND;
 char paths[W8_FRAMEWORK_GRAPH_LIMIT1412+1][256];
 const char *roots[W8_FRAMEWORK_GRAPH_LIMIT1412+2];
 unsigned count=0;
 for(unsigned i=0;i<record.count;++i){
  if(record.codes[i][38]||!win_product_guid147(record.codes[i],1))return V6_INVALID;
  char *path=paths[count];
  if(!win_component_make1412(path,256,root+sizeof(WIN_PRODUCT_BASE147)-1,record.codes[i]))return V6_INVALID;
  if(find8(path))roots[count++]=path;
 }
 roots[count++]=journal;
 return v6_remove_trees1412(m6_volume(),roots,count);
}

void w8_recover_framework_chains1412(void){
 const char base[]="/Data/Windows/InstallGenerations/";
 v6_volume *volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=volume->entries+i;
  if(entry->kind!=1||memcmp(entry->path,base,sizeof(base)-1))continue;
  const char *leaf=entry->path+sizeof(base)-1;
  if(length8(leaf)!=38+sizeof(".chain")-1||!equal8(leaf+38,".chain"))continue;
  char code[39],root[256],path[256];
  copy8(code,leaf,sizeof(code));
  copy8(path,entry->path,sizeof(path));
  if(!win_product_make147(root,sizeof(root),code))continue;
  unsigned status=rollback_framework_record1412(root,path);
  serial_text(status?"M1412_FRAMEWORK_RECOVERY_PENDING\n":"M1412_FRAMEWORK_RECOVERY_PASS\n");
 }
}

static unsigned begin_framework_rollback1412(void){
 const w8_install_target1412 *owner=&framework_chain1412.owner;
 framework_rollback1412 record={.generation=owner->generation};
 unsigned count=framework_chain1412.review.count+!framework_chain1412.standalone;
 for(unsigned i=0;i<count;++i){
  if(!(framework_chain1412.missing_before&(UINT32_C(1)<<i)))continue;
  const char *code=i==framework_chain1412.review.count?framework_chain1412.code:
                   framework_chain1412.review.choices[i].code;
  copy8(record.codes[record.count++],code,sizeof(record.codes[0]));
 }
 char journal[256];
 framework_rollback_path1412(journal,owner->root);
 if(find8(journal))return V6_BUSY;
 return v6_put(m6_volume(),journal,sizeof(record),memory_source8,&record);
}

unsigned w8_pending_framework_app1412(const char *root){
 if(!win_product_root147(root))return 0;
 char path[256];
 framework_pending_path1412(path,root);
 const v6_entry *entry=find8(path);
 if(!entry)return 0;
 uint64_t generation;
 framework_pending_app1412 pending;
 if(entry->kind!=1||entry->size!=sizeof(pending)||v6_verify(m6_volume(),path)||
    exact8(path,0,&pending,sizeof(pending))||app_generation1410(root,0,&generation))return 1;
 return pending.generation==generation;
}

static void cancel_framework_chain1412(void){framework_chain1412.live=0;}

static unsigned framework_chain_item1412(unsigned index,char source[256],
                                         const char **code,const uint8_t **digest){
 if(index==framework_chain1412.review.count){
  copy8(source,framework_chain1412.source,256);
  *code=framework_chain1412.code;
  *digest=framework_chain1412.review.source_digest;
 }else{
  unsigned n=length8(framework_chain1412.source);
  while(n&&framework_chain1412.source[n-1]!='/')--n;
  const w8_framework_choice1412 *choice=framework_chain1412.review.choices+index;
  if(n+length8(choice->source_leaf)>=256)return V6_INVALID;
  memcpy(source,framework_chain1412.source,n);
  copy8(source+n,choice->source_leaf,256-n);
  *code=choice->code;
  *digest=choice->digest;
 }
 return V6_OK;
}

static unsigned framework_chain_existing1412(const char *code,const uint8_t digest[32],unsigned *skip){
 char root[256],path[256];
 const w8_install_target1412 *owner=&framework_chain1412.owner;
 *skip=0;
 if(!win_component_make1412(root,sizeof(root),owner->root+sizeof(WIN_PRODUCT_BASE147)-1,code))return V6_INVALID;
 if(!find8(root)){
  if(win_product_completion147(path,sizeof(path),root)&&find8(path))return V6_EXISTS;
  return V6_OK;
 }
 copy8(path,root,sizeof(path));
 path_append143(path,"/product.bin",sizeof(path));
 const v6_entry *entry=find8(path);
 win_tx_header147 header;
 if(!entry||entry->kind!=1||entry->size>WIN_TX_LIMIT147||
    exact8(path,0,&header,sizeof(header))||!win_tx_header_shape147(&header,(unsigned)entry->size)||
    !win_tx_bound147(&header,root,owner->user,digest)||
    header.install_generation!=owner->generation||v6_verify(m6_volume(),path))return V6_EXISTS;
 *skip=1;
 return V6_OK;
}

static unsigned start_framework_chain_item1412(void){
 unsigned count=framework_chain1412.review.count+!framework_chain1412.standalone;
 while(framework_chain1412.step<count){
  char source[256];
  const char *code;
  const uint8_t *digest;
  unsigned index=framework_chain1412.step++;
  unsigned status=framework_chain_item1412(index,source,&code,&digest),skip=0;
  if(!status)status=framework_chain_existing1412(code,digest,&skip);
  if(status)return status;
  if(skip)continue;
  const w8_install_target1412 *owner=&framework_chain1412.owner;
  return w8_start_component1412(source,code,owner->user,digest,owner);
 }
 char journal[256],pending[256];
 framework_rollback_path1412(journal,framework_chain1412.owner.root);
 const char *markers[]={journal,pending};
 if(framework_chain1412.standalone)framework_pending_path1412(pending,framework_chain1412.owner.root);
 unsigned status=v6_remove_trees1412(m6_volume(),markers,1+framework_chain1412.standalone);
 if(status)return status;
 framework_chain1412.live=0;
 return V6_OK;
}

static unsigned prepare_framework_chain1412(unsigned job,const char *source,const char *code,
                                     const uint8_t digest[32],const w8_install_target1412 *owner,
                                     unsigned standalone){
 if(!owner||!w8_has_framework_review1412(job)||!win_product_guid147(code,1)||
    memcmp(digest,framework_review1412.source_digest,32))return V6_NOTFOUND;
 if(w8_pending()||framework_chain1412.live)return V6_BUSY;
 framework_chain1412.owner=*owner;
 framework_chain1412.standalone=standalone;
 framework_chain1412.review=framework_review1412;
 copy8(framework_chain1412.source,source,sizeof(framework_chain1412.source));
 copy8(framework_chain1412.code,code,sizeof(framework_chain1412.code));
 uint64_t free_bytes=v6_capacity(m6_volume())-v6_used(m6_volume());
 if(free_bytes<V6_PAGE)return V6_FULL;
 free_bytes-=V6_PAGE;
 if(standalone&&!owner->directory_present){
  /* The generation and pending-framework marker are separate files. */
  if(free_bytes<2u*V6_PAGE)return V6_FULL;
  free_bytes-=2u*V6_PAGE;
 }
 framework_chain1412.missing_before=0;
 for(unsigned i=0;i<=framework_chain1412.review.count;++i){
  char path[256];
  const char *id;
  const uint8_t *expected;
  unsigned status=framework_chain_item1412(i,path,&id,&expected),skip=0;
  if(status)return status;
  const v6_entry *entry=find8(path);
  uint8_t actual[32];
  if(!entry||entry->kind!=1||entry->size>WIN_MSI_SOURCE_MAX1412||
     hash_file8(path,entry->size,actual)||memcmp(actual,expected,32))return V6_NOTFOUND;
  if(!standalone||i<framework_chain1412.review.count){
   status=framework_chain_existing1412(id,expected,&skip);
   if(status)return status;
  }else skip=owner->directory_present;
  if(skip)continue;
  framework_chain1412.missing_before|=UINT32_C(1)<<i;
  uint64_t required=i==framework_chain1412.review.count?framework_chain1412.review.source_install_bytes:
                    framework_chain1412.review.choices[i].install_bytes;
  if(required<entry->size||(required&(V6_PAGE-1)))return V6_INVALID;
  if(required>free_bytes)return V6_FULL;
  free_bytes-=required;
 }
 framework_chain1412.step=0;
 return V6_OK;
}

unsigned w8_start_framework_chain1412(unsigned job,const char *source,const char *code,
                                     const uint8_t digest[32],const w8_install_target1412 *owner){
 if(!owner||owner->bootstrap||owner->requirement.error||
    !w8_install_target_current1412(W8_INSTALL,owner->root,owner->user,owner))return V6_NOTFOUND;
 unsigned prepared=prepare_framework_chain1412(job,source,code,digest,owner,0);
 if(prepared)return prepared;

 framework_chain1412.live=1;
 unsigned status=begin_framework_rollback1412();
 if(!status)status=start_framework_chain_item1412();
 if(status)cancel_framework_chain1412();
 return status;
}

unsigned w8_start_framework_app1412(unsigned job,const char *source,const char *code,
                                   const char *user,const uint8_t digest[32]){
 w8_install_target1412 owner={.command=W8_INSTALL};
 if(!user||!prefix8(source,user)||!win_product_make147(owner.root,sizeof(owner.root),code))return V6_INVALID;
 copy8(owner.user,user,sizeof(owner.user));
 unsigned existing=find8(owner.root)!=0;
 if(existing){
  char root[256];
  copy8(root,owner.root,sizeof(root));
  if(!w8_pending_framework_app1412(root)||
     w8_capture_install_target1412(W8_INSTALL,root,user,&owner))return V6_EXISTS;
  char path[256];
  copy8(path,owner.root,sizeof(path));path_append143(path,"/product.bin",sizeof(path));
  const v6_entry *entry=find8(path);
  win_tx_header147 header;
  if(!entry||entry->kind!=1||entry->size>WIN_TX_LIMIT147||exact8(path,0,&header,sizeof(header))||
     !win_tx_header_shape147(&header,(unsigned)entry->size)||v6_verify(m6_volume(),path)||
     !win_tx_bound147(&header,owner.root,user,digest)||header.install_generation!=owner.generation)return V6_EXISTS;
 }
 char marker[256];
 framework_pending_path1412(marker,owner.root);
 unsigned status=prepare_framework_chain1412(job,source,code,digest,&owner,1);
 if(status)return status;
 if(existing){
  framework_pending_app1412 pending;
  if(exact8(marker,0,&pending,sizeof(pending))||pending.generation!=owner.generation||
     memcmp(pending.graph_digest,framework_chain1412.review.graph_digest,32))return V6_NOTFOUND;
  framework_chain1412.live=1;
  status=begin_framework_rollback1412();
  if(!status)status=start_framework_chain_item1412();
 }else{
  status=w8_start_reviewed_root147(W8_INSTALL,source,owner.root,user,W8_FRAMEWORK_CHAIN_APP1412,digest,0);
  if(status)return status;
  framework_pending_app1412 pending={.generation=spaces142[0]->app_generation1410};
  memcpy(pending.graph_digest,framework_chain1412.review.graph_digest,32);
  status=v6_put(m6_volume(),marker,sizeof(pending),memory_source8,&pending);
  if(status){w8_cancel();return status;}
  framework_chain1412.live=2;
 }
 if(status)cancel_framework_chain1412();
 return status;
}

static unsigned rollback_framework_components1412(void){
 const char *root=framework_chain1412.owner.root;
 char journal[256];
 framework_rollback_path1412(journal,root);
 return rollback_framework_record1412(root,journal);
}

static unsigned advance_framework_chain1412(unsigned code){
 if(!framework_chain1412.live)return 0;
 if(code){
  if(framework_chain1412.step){
   unsigned rollback=rollback_framework_components1412();
   copy8(root_end_message142,rollback?"Framework installation failed. Re-review to recover the remaining packages.":
                                     "Framework installation failed. New components were discarded.",sizeof(root_end_message142));
   copy8(root_info142->message,root_end_message142,sizeof(root_info142->message));
  }
  cancel_framework_chain1412();return 0;
 }
 serial_text("M1412_FRAMEWORK_CHAIN_STEP\n");
 unsigned status=V6_OK;
 if(framework_chain1412.live==2){
  w8_install_target1412 *owner=&framework_chain1412.owner;
  char root[256],user[256];
  copy8(root,owner->root,sizeof(root));copy8(user,owner->user,sizeof(user));
  status=w8_capture_install_target1412(W8_INSTALL,root,user,owner);
  framework_chain1412.live=1;
  if(!status)status=begin_framework_rollback1412();
 }
 if(!status)status=start_framework_chain_item1412();
 if(!status&&framework_chain1412.live)return 1;
 unsigned rollback=status&&framework_chain1412.step?rollback_framework_components1412():0;
 cancel_framework_chain1412();
 if(status){
  root_info142->status=status;
  root_terminal142=3;
  copy8(root_end_message142,rollback?"Framework chain stopped. Re-review to resume the remaining packages.":
                                     "Framework chain stopped. New components were discarded.",sizeof(root_end_message142));
  copy8(root_info142->message,root_end_message142,sizeof(root_info142->message));
 }else copy8(root_info142->message,"Installed the reviewed framework chain for the selected app.",sizeof(root_info142->message));
 return 0;
}

static int64_t framework_graph_review1412(uint64_t address){
 if(active_space142||input8.command!=W8_PREVIEW||!prefix8(input8.source,input8.user_root))return -5;
 w8_framework_review1412 review;
 if(user8(address,&review,sizeof(review),0))return -998;
 if(!review.count||review.count>W8_FRAMEWORK_GRAPH_LIMIT1412)return -87;
 const v6_entry *input=find8(input8.source);
 uint8_t digest[32];
 if(!input||input->kind!=1||input->size>WIN_MSI_SOURCE_MAX1412||
    hash_file8(input8.source,input->size,digest)||memcmp(review.source_digest,digest,32))return -2;
 static const char domain[]="Engacer OS MSIX framework graph";
 engine_sha256_context hash;
 engine_sha256_init(&hash);
 if(!engine_sha256_update(&hash,domain,sizeof(domain))||
    !engine_sha256_update(&hash,review.source_digest,32))return -87;
 unsigned directory=length8(input8.source);
 while(directory&&input8.source[directory-1]!='/')--directory;
 for(unsigned i=0;i<review.count;++i){
  const w8_framework_choice1412 *choice=review.choices+i;
  if(!terminated142(choice->source_leaf,sizeof(choice->source_leaf))||
     !terminated142(choice->code,sizeof(choice->code))||
     !win_product_guid147(choice->code,1))return -87;
  unsigned bytes=length8(choice->source_leaf);
  if(bytes<=5||!equal8(choice->source_leaf+bytes-5,".msix")||
     directory+bytes>=256||!win_tx_relative147(choice->source_leaf,'/'))return -87;
  for(unsigned j=0;j<bytes;++j)if(choice->source_leaf[j]=='/')return -87;
  for(unsigned j=0;j<i;++j)
   if(win_tx_equal147(choice->source_leaf,review.choices[j].source_leaf)||
      equal8(choice->code,review.choices[j].code))return -87;
  char source[256];
  memcpy(source,input8.source,directory);
  copy8(source+directory,choice->source_leaf,sizeof(source)-directory);
  const v6_entry *candidate=find8(source);
  if(!candidate||candidate->kind!=1||candidate->size>WIN_MSI_SOURCE_MAX1412||
     hash_file8(source,candidate->size,digest)||memcmp(choice->digest,digest,32))return -2;
  if(!engine_sha256_update(&hash,choice->digest,32))return -87;
 }
 if(!engine_sha256_final(&hash,digest)||memcmp(review.graph_digest,digest,32))return -87;
 framework_review1412=review;
 framework_review_job1412=root_info142->job_id147;
 return 0;
}
static int64_t dependency_request1412(uint64_t address,unsigned resolved){
 if(group142[active_space142]>=JOBS142||!foreground_space1411(active_space142)||input8.command!=W8_RUN||
    installer_authority147())return -5;
 w8_dependency_request1412 request;
 if(user8(address,&request,sizeof(request),0))return -998;
 private_space142 *space=spaces142[active_space142];
 if(resolved){
  if(!leader142[active_space142]||request.error||!valid_dependency_component1412(&request))return -87;
  if(space->dependency_resolution1412!=DEPENDENCY_UNCHECKED1412)return 0;
  w8_dependency_request1412 saved;
  char root[256];if(!app_owner_root1412(space,root))return -87;
  unsigned status=w8_saved_dependency1412(root,input8.user_root,&saved);
  if(status==V6_NOTFOUND)space->dependency_resolution1412=DEPENDENCY_ABSENT1412;
  else if(!status&&request.machine==saved.machine&&win_tx_equal147(request.component,saved.component)&&
          !memcmp(request.version,saved.version,sizeof(request.version)))
   space->dependency_resolution1412=DEPENDENCY_MATCHED1412;
  return 0;
 }
 if(!valid_dependency_request1412(&request))return -87;
 job142(group142[active_space142])->dependency1412=request;
 copy8(job142(group142[active_space142])->dependency_app1412,space->app_id1410,sizeof(job142(group142[active_space142])->dependency_app1412));
 copy8(job142(group142[active_space142])->dependency_owner1412,space->named_owner1410,sizeof(job142(group142[active_space142])->dependency_owner1412));
 job142(group142[active_space142])->dependency_generation1412=space->app_generation1410;
 ++job142(group142[active_space142])->revision;
 return 0;
}
#endif
/* Resize at the shared file position. Both entry points resolve a live
 * handle before this check. Do not silently extend a read-only grant. */
static unsigned file_end36(file8 *grant){
 if(!(grant->access&2))return 5;
 return file_resize143(file_objects143[grant->object],*file_position143(grant));
}
/* Shared V6 cursor for Win64 and i386. The cursor is the next volume
 * index, zero denotes exhaustion and negative values carry OS errors. */
static int64_t directory_next36(const char *path,uint64_t cursor,w8_file_info *info){
 if(!path8(path,0))return -5;
 const v6_entry *directory=find8(path);
 if(!directory)return -3;
 if(directory->kind!=2)return -267;
 if(cursor>=V6_ENTRIES)return 0;
 unsigned prefix=length8(path);
 for(unsigned i=(unsigned)cursor;i<V6_ENTRIES;++i){
  const v6_entry *entry=m6_volume()->entries+i;
  if(!entry->kind||memcmp(entry->path,path,prefix)||entry->path[prefix]!='/')continue;
  const char *name=entry->path+prefix+1;
  unsigned nested=0;
  while(*name)if(*name++=='/')nested=1;
  if(nested)continue;
#ifdef ENGINE_M14
  if(bundle_control_path1410(entry->path)&&!app_work_grant1411(entry->path))continue;
#endif
  unsigned error=information8(entry,info);
  return error?-(int64_t)error:(int64_t)i+1;
 }
 return 0;
}
/* BY_HANDLE_FILE_INFORMATION has the same 52-byte ABI on both targets.
 * V6 has no volume serial. The index is meaningful for the live entry
 * only and may be reused after deletion. V6 has no hard links. */
static int64_t file_handle_info36(file_object143 *object,uint64_t out){
 if(!out)return -87;
 uint32_t data[13]={0};
 if(!user_access142(out,sizeof(data),2))return -998;
 const v6_entry *entry=find8(object->path);
 if(!entry)return -2;
 uint64_t index=(uint64_t)(entry-m6_volume()->entries)+1;
 data[0]=object->metadata.attributes;
 memcpy(data+1,object->metadata.times,24);
 data[8]=(uint32_t)(object->size>>32);data[9]=(uint32_t)object->size;
 data[10]=1;
 data[11]=(uint32_t)(index>>32);data[12]=(uint32_t)index;
 return user8(out,data,sizeof(data),1)?-998:0;
}
/* Yield through the scheduler even for Sleep(0). A finite delay uses
 * the same tick source as choose_thread142 and the deadline scan. */
static void sleep_thread36(trap_frame *frame,unsigned delay,unsigned park,uint64_t address){
 thread142 *t=threads142+current142;
 t->state=delay?(park?T142_PARK:T142_SLEEP):T142_READY;
 t->address=park?address:0;
 t->deadline=delay==UINT32_MAX?UINT64_MAX:m3_clock_ticks()*W8_CLOCK_QUANTUM_MS+delay;
 context8=*frame;context8.rax=0;w8_active=0;w8_escape();
}
#include "processor_info36.inc"
/* Both ABIs reach this operation only after path resolution. Recheck
 * the write grant and the directory contents at mutation time. */
static int64_t directory_change36(const char *path,unsigned b){
 if(b!=16&&b!=17)return -87;
 if(b==16&&profile_ancestor36(path))return -183;
 if(!path8(path,1))return -5;const v6_entry*entry=find8(path);if(b==17){if(!entry)return -3;if(entry->kind!=2)return -267;for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*child=m6_volume()->entries+i;if(child->kind&&!equal8(child->path,path)&&prefix8(child->path,path)){
#ifdef ENGINE_M14
    if(removable_bundle_tree1410(path))break;
#endif
    return -145;
   }}return -(int64_t)file_delete143(path);}
   if(entry)return -183;
   char parent[256];copy8(parent,path,256);unsigned n=length8(parent);
   while(n&&parent[n-1]!='/')--n;
   if(!n)return -3;
   parent[n-1]=0;
   const v6_entry*directory=find8(parent);
#ifdef ENGINE_M14
   /* Fusion provides its randomized download-cache path before populating it. */
   if(!directory&&assembly_download_parent1411(parent)){
    unsigned error=protected_prepare143(parent);
    if(error)return -(int64_t)error;
    directory=find8(parent);
   }
#endif
   if(!directory||directory->kind!=2)return -3;
   return v6_mkdir(m6_volume(),path)?-1117:0;
}
#ifdef ENGINE_M14
#include "shell_operation36.inc"
#include "execute36.inc"
#endif
/* The caller bounds this page-aligned interval to one private allocation.
 * Validate the whole range before returning any physical frames. */
static int64_t decommit36(uint64_t base,uint64_t bytes){
#ifdef ENGINE_M14
 if(mdl_range_pinned1413(base,bytes)||mdl_view_range1413(base,bytes))return -5;
#endif
 for(uint64_t at=base;at<base+bytes;at+=4096){
  uint64_t *p=pte8(at,0);
  if(!p||!(*p&(1|RESERVED141))||!(*p&4))return -487;
#ifdef ENGINE_M14
  if((*p&MAP_SHARED146)||((*p&1)&&whp1413_page_mapped(*p&WHP1413_PAGE_ADDRESS)))return -5;
#endif
 }
 for(uint64_t at=base;at<base+bytes;at+=4096){
  uint64_t *p=pte8(at,0),old=*p;
  if(old&PAGE_UNCOMMITTED1411)continue;
  *p=RESERVED141|4|NX|PAGE_UNCOMMITTED1411|(old&WRITE_WATCH1411);
  __asm__ volatile("invlpg (%0)"::"r"(at):"memory");
  if(old&1)free_owned8(old&UINT64_C(0x000ffffffffff000));
  account_memory1411(-(int)(old&1),-1);
 }
 return 0;
}
static int64_t dispatch8(trap_frame*f){
#ifdef ENGINE_M14
 /* Review and file inspection read metadata before an installation generation exists.
    Installer authority and child admission still require an installed generation. */
 if(!app_context_matches1410(spaces142[active_space142],1)&&
    f->rax!=W8_SYS_EXIT&&f->rax!=W8_SYS_THREAD_EXIT&&f->rax!=W8_SYS_OUTPUT)return -5;
 /* A DPC may set an owned event without blocking. Keep waits, handle
    mutations and other synchronization operations at their usual level. */
 unsigned signal_event=f->rax==W8_SYS_SYNC_OPERATION&&f->rsi==1&&
                       !f->rdx&&(!f->r10||f->r10==1)&&!f->r8;
 if(threads142[current142].driver_spin_count1413&&!signal_event&&
    f->rax!=W8_SYS_WDM_SPIN1413&&f->rax!=W8_SYS_EXIT&&f->rax!=W8_SYS_OUTPUT)return -87;
#endif
 uint64_t a=f->rdi,b=f->rsi,c=f->rdx,d=f->r10,e=f->r8;char path[256];
#ifdef ENGINE_M14
 process_object142 *child19=&process_objects142[spaces142[active_space142]->object];
 if(child19->msi_child19&&!helper_call19(f->rax,a,b))return -5;
#endif
 switch(f->rax){
 case W8_SYS_UI144:return ui_syscall144(a,b,c,d,e,f);
#ifdef ENGINE_M14
 case W8_SYS_WDM_SPIN1413:return d||e?-87:driver_spin_call1413(a,b,c);
 case W8_SYS_MSI_CHILD19:return c||d||e?-87:create_process142(a,b,0,1);
 case W8_SYS_PE32_INSPECT20:return b||c||d||e?-87:pe32_inspect20(a);
 case W8_SYS_MSI_OUTPUT19:return c||d||e?-87:helper_output19(a,b);
 case W8_SYS_OFFER18:return d||e?-87:offer18(a,b,c);
 case W8_SYS_VM_REJECTED:{
  /* Advisory count from the runtime, never an allocation or a policy decision. */
  if(a<W8_LIMIT||!b||(a&4095)||(b&4095)||c||d||e)return -87;
  task_usage *u=task_usage_by_slot+active_space142;
  if(!u->high_hints)u->first_hint=a;
  ++u->high_hints;u->last_hint=a;
  return 0;
 }
 case W8_SYS_LOOP_STREAM147:return loop_call147(a,b,c,d,e);
 case W8_SYS_WDM_MDL1413:
  if(a==W8_MDL_MAP1413)return mdl_view_map1413(b,c,d,e);
  if(a==W8_MDL_UNMAP1413)return c||d||e?-87:mdl_view_unmap1413(b);
  return e?-87:mdl_pin_call1413(a,b,c,d);
 case W8_SYS_MAPPING146:return e?-87:mapping_call146(a,b,c,d);
 case W8_SYS_PIPE147:return e?-87:pipe_call147(a,b,c,d,f);
 case W8_SYS_ALIAS147:return alias_set147(a,b,c,d,e);
 case W8_SYS_STREAM147:return stream_call147(a,b,c,d,e);
 case W8_SYS_MAINTAIN1410:return b||c||d||e?-87:maintain_call1410(a);
 case W8_SYS_PRINT1413:
  if(e)return -87;
  if(!device_installation_current1413())return -5;
  return printer_call1413(a,b,c,d);
 case W8_SYS_WHP1413:
  if(a>UINT32_MAX)return (int32_t)0x80070057u;
  if(!device_installation_current1413())return (int32_t)0x80070005u;
  return whp1413_call((unsigned)a,b,c,d,e);
 case W8_SYS_RAWINPUT1413:
    if(!device_installation_current1413())return -5;
    return a<=W8_RAW_INFO1413?raw_input1413(a,b,c,d,e):raw_report1413(a,b,c,d,e);
 case W8_SYS_UART36:
  if(e||a>8)return -87;
  if(!device_installation_current1413())return -5;
  return uart_operation36((unsigned)a,b,c,d);
 case W8_SYS_USB_INTERFACE1413:
  if(e)return -87;
  if(!device_installation_current1413())return -5;
  return usb_interface_call1413(a,b,c,d);
 case W8_SYS_GPU1413:
#ifndef ENGINE_SETUP_MEDIA75
  if(e)return -87;
  if(!device_installation_current1413())return -5;
  switch(a){
  case W8_GPU_CREATE1413:return b>GPU1413_MAX_WIDTH||c>GPU1413_MAX_HEIGHT||d?-87:
                                 gpu1413_open(input8.process_id,(unsigned)b,(unsigned)c);
  case W8_GPU_CLEAR1413:return c>UINT32_MAX||d?-87:gpu1413_clear_owned(input8.process_id,b,(uint32_t)c);
  case W8_GPU_READ1413:return d>GPU1413_MAX_WIDTH*GPU1413_MAX_HEIGHT?-87:
     gpu1413_read_owned(input8.process_id,b,c,d?(unsigned)d:GPU1413_PIXELS,user8);
  case W8_GPU_RECT1413:{
   gpu1413_rect rect;
   if(d)return -87;
   if(user8(c,&rect,sizeof(rect),0))return -998;
   return gpu1413_rect_owned(input8.process_id,b,&rect);
  }
  case W8_GPU_DELETE1413:return c||d?-87:gpu1413_close_owned(input8.process_id,b);
  case W8_GPU_RESIZE1413:return c>GPU1413_MAX_WIDTH||d>GPU1413_MAX_HEIGHT?-87:
                                 gpu1413_resize_owned(input8.process_id,b,(unsigned)c,(unsigned)d);
  default:return -87;
  }
#else
  return -50;
#endif
 case W8_SYS_AUDIO1413:
  if(b||c||d||e)return -87;
  if(!device_installation_current1413())return -5;
  if(!a){audio74_release(input8.process_id);return 0;}
  if(string8(a,path,sizeof(path)))return -998;
  if(!path_content1410(path))return -5;
  switch(audio74_play_owned(input8.process_id,path)){
  case AUDIO74_STARTED:return 0;
  case AUDIO74_BUSY:return -170;
  case AUDIO74_BAD_SOURCE:return -13;
  default:return -1117;
  }
 case W8_SYS_DEPENDENCY1412:
  if(b==W8_DEPENDENCY_LIBRARY1412)return !c||d||e?-87:dependency_library1412(a,c,0);
  if(b==W8_DEPENDENCY_GRAPH_REVIEW1412)return c||d||e?-87:framework_graph_review1412(a);
  if(b==W8_DEPENDENCY_CONFLICT1412)return c>1||d||e?-87:dependency_library1412(a,0,1+(unsigned)c);
  return b>W8_DEPENDENCY_VERIFIED1412||c||d||e?-87:dependency_request1412(a,(unsigned)b);
#endif
 case W8_SYS_PATH143:return e?-87:path_syscall143(a,b,c,d);
 case W8_SYS_REGISTRY143:return c||d||e?-87:registry_syscall143(a,b);
 case W8_SYS_TEXT143:if(d||e)return -87;if(a==1)return text_compare143(b,c);if(a==2)return text_find143(b,c);return -87;
 case W8_SYS_PAGE145:{
  /* Probe the complete range and old-protection output before changing any PTE. */
  if(e||!b||(a&4095)||(b&4095)||!user_range8(a,b)||b>32*1024*1024)return -87;
  unsigned image_write=0;
#ifdef ENGINE_M14
  if(mdl_range_pinned1413(a,b)||mdl_view_range1413(a,b))return -5;
  if(c==11){
   if(a<UINT64_C(0x110000000)||b!=4096)return -50;
   image_write=1;
   c=7;
  }
#endif
  if(c!=1&&c!=3&&c!=5&&!image_write)return -50;
  unsigned old=0;
  for(uint64_t at=a;at<a+b;at+=4096){uint64_t*p=pte8(at,0);if(!p||!(*p&(1|RESERVED141))||(*p&PAGE_UNCOMMITTED1411))return -487;
#ifdef ENGINE_M14
 if(whp1413_page_mapped(*p&WHP1413_PAGE_ADDRESS))return -5;
 if((*p&MAP_SHARED146)&&(image_write||!mapping_protect146(at,(unsigned)c)))return -5;
#endif
 if(image_write&&(!(*p&1)||(*p&2)))return -50;
 if(at==a)old=(*p&NX)?((*p&2)?4:2):((*p&2)?64:32);}
  if(user8(d,&old,sizeof(old),1))return -998;
  for(uint64_t at=a;at<a+b;at+=4096){uint64_t*p=pte8(at,0);*p=(*p&~(NX|UINT64_C(2)))|((c&2)?2:0)|((c&4)?0:NX);__asm__ volatile("invlpg (%0)"::"r"(at):"memory");}
  return 0;
 }
 case W8_SYS_MAP:
  if(d>1||e)return -87;
  if(c==7&&(d||a<UINT64_C(0x128000000)||
     a>=UINT64_C(0x138000000)||b>UINT64_C(0x138000000)-a))return -87;
  if(map8(a,b,(unsigned)c))return 1;
  if(d)for(uint64_t at=a;at<a+b;at+=4096)*pte8(at,0)|=WRITE_WATCH1411;
  return 0;
 case W8_SYS_RESERVE:{
  if(d==3)return e||c!=3||f->cs==0x3b?-87:commit_stack1411(a,b,f->rsp);
  if(!d&&!e)return c==7?-87:reserve141(a,b,(unsigned)c,1);
  unsigned large=a>=W8_LARGE_VM_BASE1411;
  uint64_t end=large?W8_LIMIT:UINT64_C(0x138000000);
  if(d==4){
   if(c||e||!b||(a&4095)||(b&4095)||a<UINT64_C(0x128000000)||
      a>=end||b>end-a)return -87;
   return decommit36(a,b);
  }
  if(d>2||!d||e>1||(d==2&&e)||!b||
     b>(large&&d==1?W8_LARGE_VM_MAX1411:32u*1024u*1024u)||
     (a&4095)||(b&4095)||a<UINT64_C(0x128000000)||
     a>=end||b>end-a||(c!=1&&c!=3&&c!=7))return -87;
  if(d==1){
   if(reserve141(a,b,(unsigned)c,2))return -8;
#ifdef ENGINE_M14
   task_usage *u=task_usage_by_slot+active_space142;
   ++u->reserves;
   if(u->high_hints&&!u->after_hint){u->after_hint=a;u->after_size=b;}
#endif
   for(uint64_t at=a;at<a+b;at+=4096)
    *pte8(at,0)|=PAGE_UNCOMMITTED1411|(e?WRITE_WATCH1411:0);
   return 0;
  }
  for(uint64_t at=a;at<a+b;at+=4096){
   uint64_t *pte=pte8(at,0);
   if(!pte||!(*pte&(1|RESERVED141)))return -487;
#ifdef ENGINE_M14
   if(*pte&MAP_SHARED146)return -487;
#endif
  }
  for(uint64_t at=a;at<a+b;at+=4096){
   uint64_t *pte=pte8(at,0);
   if(*pte&PAGE_UNCOMMITTED1411){
    *pte=(*pte&~(PAGE_UNCOMMITTED1411|2|NX))|((c&2)?2:0)|((c&4)?0:NX);
    account_memory1411(0,1);
   }
  }
  return 0;
 }
 case W8_SYS_SYNC_CREATE:return create_sync142(a,b,c,d,e);
 case W8_SYS_SYNC_OPERATION:return operate_sync142(a,b,c,d);
 case W8_SYS_SYNC_CLOSE:return close_sync142(a);
 case W8_SYS_WAIT_OBJECTS:return wait_objects142(f,a);
 case W8_SYS_PROCESS_EPOCH:return (int64_t)spaces142[active_space142]->wait_epoch;
 case W8_SYS_STACK_GUARANTEE1411:return b||c||d||e?-87:set_stack_guarantee1411(a);
 case W8_SYS_EXCEPTION_REGISTER:if(!access_exception142(a,4))return -1;spaces142[active_space142]->exception_entry=a;return 0;
 case W8_SYS_EXCEPTION_RETURN:return return_exception142(f,a);
 case W8_SYS_SOFTWARE148:return software_exception148(f,a,b,c,d);
#ifdef ENGINE_M14
 case W8_SYS_EXE148:return exe_syscall148(f,a,b,c,d,e);
#endif
 case W8_SYS_VM_QUERY1411:return vm_query1411(a,b,c,d,e);
 case W8_SYS_WRITE_WATCH1411:return write_watch1411(a,b,c,d,e);
 case W8_SYS_VM_LOCK1411:return c>1||d||e?-87:virtual_lock1411(a,b,(unsigned)c);
 case W8_SYS_VMINFO:{
  uint64_t values[4]={virtual_pages141,count8,lazy_faults141,OWN8};
#ifdef ENGINE_M14
  if(b==2&&!e)return working_set36(a,c,d);
  if(b==1&&!c&&!d&&!e){
   uint64_t total=(uint64_t)VIRTUAL141_PAGES*4096;
   uint64_t used=virtual_pages141*4096;
   uint64_t available[2]={total,used<total?total-used:0};
   return user8(a,available,sizeof(available),1)?-998:0;
  }
#endif
  return b||c||d||e||user8(a,values,sizeof(values),1)?-1:0;
 }
 case W8_SYS_UNMAP:case W8_SYS_PROTECT:{
  if(!b||(a&4095)||(b&4095)||!user_range8(a,b)||
     b>((f->rax==W8_SYS_UNMAP&&a>=W8_LARGE_VM_BASE1411)?W8_LARGE_VM_MAX1411:mapping_limit141(a,b)))return -1;
  if(f->rax==W8_SYS_PROTECT&&c!=1&&c!=3&&c!=5)return -1;
#ifdef ENGINE_M14
  if(mdl_range_pinned1413(a,b)||mdl_view_range1413(a,b))return -5;
#endif
  for(uint64_t at=a;at<a+b;at+=4096){uint64_t*p=pte8(at,0);if(!p||!(*p&(1|RESERVED141)))return -1;
#ifdef ENGINE_M14
 if(f->rax==W8_SYS_PROTECT&&whp1413_page_mapped(*p&WHP1413_PAGE_ADDRESS))return -1;
 if((*p&MAP_SHARED146)&&(f->rax==W8_SYS_UNMAP||!mapping_protect146(at,(unsigned)c)))return -1;
#endif
 }
  for(uint64_t at=a;at<a+b;at+=4096){uint64_t*p=pte8(at,0),physical=*p&UINT64_C(0x000ffffffffff000);if(f->rax==W8_SYS_UNMAP){unsigned present=*p&1;account_memory1411(-(int)present,-!(*p&PAGE_UNCOMMITTED1411));*p=0;if(present)free_owned8(physical);--virtual_pages141;}else *p=physical|(*p&(WRITE_WATCH1411|PAGE_DIRTY1411|PAGE_LOCKED1411|PAGE_UNCOMMITTED1411))|
#ifdef ENGINE_M14
 (*p&MAP_SHARED146)|
#endif
 ((*p&1)?5:RESERVED141|4)|((c&2)?2:0)|((c&4)?0:NX);__asm__ volatile("invlpg (%0)"::"r"(at):"memory");}return 0;
 }
 case W8_SYS_FILE_OPEN143:{w8_file_request143 request;if(b||c||d||e||user8(a,&request,sizeof(request),0)||!terminated142(request.path,256))return -87;int64_t slot=file_open143(request.path,request.access,request.share,request.creation,request.flags,0);return slot<0?slot:(int64_t)file_token143((unsigned)slot);}
 case W8_SYS_FILE_OP143:{
#ifdef ENGINE_M14
  if(!a&&b==19)return shell_operation36(c,0);
  if(!a&&b==W8_FILE_REPLACE36){
   char replacement[256],backup[256];
   if(string8(c,path,256)||string8(d,replacement,256)||(e&&string8(e,backup,256)))return -998;
   return -(int64_t)file_replace36(path,replacement,e?backup:0);
  }
  if(!a&&b==20)return shell_execute36(c,0);
#endif
  if(!a&&b>=10&&b<=18&&b!=12&&b!=13){char target[256];if(string8(c,path,256))return -998;
  if(b==18){
   w8_file_info information;
   int64_t next=directory_next36(path,e,&information);
   if(next>0&&user8(d,&information,sizeof(information),1))return -998;
   return next;
  }
  if(b==10)return -(int64_t)file_delete143(path);if(b==14)return -(int64_t)file_attributes143(path,(unsigned)d);
  if(b==15){
#ifdef ENGINE_M14
   /* A single embedded EXE cannot supply a sidecar. Check for absence
      without granting access to the staging directory or undeclared data. */
   if(child19->msi_child19){
    unsigned n=length8(input8.source);
    if(length8(path)==n+5&&!memcmp(path,input8.source,n)&&equal8(path+n,".deps"))
     return find8(path)?-5:-2;
   }
#endif
   if(!path8(path,0)&&!profile_ancestor36(path))return -5;const v6_entry*entry=find8(path);if(!entry)return -2;w8_file_info information;unsigned error=information8(entry,&information);if(error)return -(int64_t)error;return user8(d,&information,sizeof(information),1)?-998:0;}
  if(b==16||b==17)return directory_change36(path,(unsigned)b);
  if(string8(d,target,256))return -998;return -(int64_t)file_move143(path,target,(unsigned)e);}int slot=file_handle143(a);if(slot<0)return -6;file8*grant=files8+slot;file_object143*object=file_objects143[grant->object];
  switch(b){case 1:return d>4096?-87:file_read143((unsigned)slot,c,(unsigned)d);case 2:return d>4096?-87:file_write143((unsigned)slot,c,(unsigned)d);
   case 3:return file_seek143((unsigned)slot,(int64_t)c,(unsigned)d);case 4:return (int64_t)object->size;
   case 5:return -(int64_t)file_end36(grant);
   case 6:return !(grant->access&2)?-5:-(int64_t)file_flush143(object);
   case 7:return -(int64_t)close8((unsigned)slot,1);
   case W8_FILE_HANDLE_INFO36:return file_handle_info36(object,c);
#ifdef ENGINE_M14
   case W8_FILE_STANDARD36:{
    if(d||e)return -87;
    /* V6 commits ordinary files in complete pages. Count the space
     * needed for the live size, including a not-yet-flushed tail. */
    uint64_t data[3]={(object->size+V6_PAGE-1)&~(uint64_t)(V6_PAGE-1),object->size,
                      1u|((uint64_t)!!object->delete_pending<<32)};
    return user8(c,data,sizeof(data),1)?-998:0;
   }
   case W8_FILE_RESIZE36:
    if((int64_t)c<0||d||e)return -87;
    if(!(grant->access&2))return -5;
    return -(int64_t)file_resize143(object,c);
   case W8_FILE_REOPEN36:{
    if(c>UINT32_MAX||d>7||e>UINT32_MAX)return -87;
    if(file_object_slot143(object->path)!=grant->object)return -6;
    int64_t opened=file_open143(object->path,(unsigned)c,(unsigned)d,3,(unsigned)e,0);
    return opened<0?opened:(int64_t)file_token143((unsigned)opened);
   }
   case W8_FILE_NT_READ36:case W8_FILE_NT_WRITE36:{
    unsigned writing=b==W8_FILE_NT_WRITE36;
    if(d>UINT32_MAX||c+d<c)return -87;
    if(!(grant->access&(writing?2:1)))return -5;
    uint64_t *cursor=file_position143(grant),saved=*cursor;
    if(e==UINT64_MAX&&writing)e=object->size;
    if(e==UINT64_MAX-1){
     if(!(grant->mode&0x20))return -87;
     e=saved;
    }
    if(e>INT64_MAX-d)return -87;
    // Keep an explicit seek and transfer together. Overlapped handles
    // have no shared position to advance.
    *cursor=e;
    unsigned done=0;
    int64_t count=0;
    while(done<d){
     unsigned part=d-done>4096?4096:(unsigned)d-done;
     count=writing?file_write143((unsigned)slot,c+done,part):
                   file_read143((unsigned)slot,c+done,part);
     if(count<0)break;
     done+=(unsigned)count;
     if(count<part)break;
    }
    if(!(grant->mode&0x20)||(!done&&d))*cursor=saved;
    if(count<0)return count;
    return done;
   }
   case W8_FILE_FINAL_PATH36:{
    if(d||e)return -87;
    char path[256]={0};
    copy8(path,object->path,sizeof(path));
    return user8(c,path,sizeof(path),1)?-998:0;
   }
   case W8_FILE_QUERY_DACL36:case W8_FILE_SET_DACL36:
    return -(int64_t)grant_dacl36(grant,object,b==W8_FILE_SET_DACL36,c,d,e);
   case W8_FILE_DUPLICATE36:
    if(c>1||d||e)return -87;
    return file_duplicate36(grant,(unsigned)c);
#endif
   case W8_FILE_GET_TIMES:
    if(d||e)return -87;
    /* FILE_READ_ATTRIBUTES is part of the generic read grant. */
    if(!(grant->access&8u))return -5;
    return user8(c,object->metadata.times,sizeof(object->metadata.times),1)?-998:0;
   case 8:case 9:{w8_file_info info;memset(&info,0,sizeof(info));
    if(b==9){if(!(grant->access&18)||!path8(grant->path,1))return -5;if(user8(c,&info,sizeof(info),0))return -998;return -(int64_t)file_set_metadata143(object,&info);}
    info.size=object->size;info.kind=1;info.attributes=object->metadata.attributes;memcpy(info.time,object->metadata.times,sizeof(info.time));const v6_entry*entry=find8(object->path);info.identity=entry?(uint64_t)(entry-m6_volume()->entries)+1:0;return user8(c,&info,sizeof(info),1)?-998:0;}
#ifdef ENGINE_M14
   case W8_FILE_GET_INHERIT1411:return c||d||e?-87:(int64_t)grant->inherit;
   case W8_FILE_SET_INHERIT1411:
    if(c>1||d||e)return -87;
    grant->inherit=(unsigned)c;return 0;
   case W8_FILE_COPY148:return d||e?-87:file_copy148((unsigned)slot,c);
   case W8_FILE_QUERY_MODE1413:return c||d||e?-87:(int64_t)grant->mode;
   case W8_FILE_CONTROL1413:
    if(d||e)return -87;
    if(!device_installation_current1413())return -5;
    return file_control1413(grant,object,c);
   case W8_FILE_APPEND1413:{
    if(e||d>4096)return -87;
    if(!(grant->access&2))return -5;
    uint64_t *position=file_position143(grant),previous=*position;
    *position=object->size;
    int64_t written=file_write143((unsigned)slot,c,(unsigned)d);
    if(written<0)*position=previous;
    return written;
   }
   case W8_FILE_WRITE148:return e||d>UINT32_MAX?-87:file_write_large148((unsigned)slot,c,(unsigned)d);
   case W8_FILE_READ_AT1411:case W8_FILE_WRITE_AT1411:{
    if(d>4096)return -87;
    uint64_t saved=(*file_position143(grant));
    (*file_position143(grant))=e;
    int64_t count=b==W8_FILE_READ_AT1411?file_read143((unsigned)slot,c,(unsigned)d):
                                         file_write143((unsigned)slot,c,(unsigned)d);
    (*file_position143(grant))=saved;
    return count;
   }
#endif
   case 12:case 13:return d||e?-87:file_lock_call143(f,(unsigned)slot,a,c,b==13);
   default:return -50;
  }
 }
 case W8_SYS_OPEN:{if(string8(a,path,256)||b>2)return -1;return file_open143(path,b?2:1,b?0:1,b==2?1:b?2:3,0,1);}
 case W8_SYS_READ:return a>=32||c>4096?-6:file_read143((unsigned)a,b,(unsigned)c);
 case W8_SYS_WRITE:return a>=32||c>4096?-6:file_write143((unsigned)a,b,(unsigned)c);
 case W8_SYS_SEEK:return a>=32?-6:file_seek143((unsigned)a,(int64_t)b,(unsigned)c);
 case W8_SYS_CLOSE:if(b>1||a>=32)return -1;return close8((unsigned)a,b?0:1)?-1:0;
 case W8_SYS_STAT:{if(string8(a,path,256)||!path8(path,0))return -1;const v6_entry*e=find8(path);if(!e)return -1;w8_file_info result;if(information8(e,&result))return -1;return user8(b,&result,sizeof(result),1)?-1:0;}
 case W8_SYS_ENUM:{
  if(string8(a,path,256)||!path8(path,0)||c>=V6_ENTRIES)return -1;unsigned len=length8(path);v6_volume*v=m6_volume();
  for(unsigned i=(unsigned)c;i<V6_ENTRIES;++i){const v6_entry*e=v->entries+i;if(!e->kind||memcmp(e->path,path,len)||e->path[len]!='/')continue;const char*p=e->path+len+1;unsigned slash=0;while(*p)if(*p++=='/')slash=1;if(slash)continue;
#ifdef ENGINE_M14
   if(bundle_control_path1410(e->path)&&!app_work_grant1411(e->path))continue;
#endif
   w8_file_info result;if(information8(e,&result)||user8(b,&result,sizeof(result),1))return -1;return i+1;}return 0;
 }
 case W8_SYS_MKDIR:case W8_SYS_DELETE:{if(string8(a,path,256)||b>1||c||d||e)return -1;if(!path8(path,1)
#ifdef ENGINE_M14
 &&!(f->rax==W8_SYS_MKDIR&&installer_authority147()&&installer_user_grant147(path,1))
#endif
 ){return -1;}
 unsigned s=f->rax==W8_SYS_MKDIR?v6_mkdir(m6_volume(),path):file_delete143(path);if(b&&s==V6_EXISTS)return -80;if(!s&&f->rax==W8_SYS_MKDIR&&input8.command==W8_INSTALL&&equal8(path,input8.product_root))created_root8=1;return !s||s==V6_EXISTS?0:-1;}
 case W8_SYS_MOVE:{
#ifdef ENGINE_M14
 if(c==3){
  if(input8.command!=W8_INSTALL||!installer_authority147()||!b||b>V6_GROUP||d||e)return -87;
  /* The installer needs this snapshot only during one atomic move.
   * Keep the 64 KiB maximum out of the low-memory boot image. */
  unsigned pages=(unsigned)((b*sizeof(v6_move)+4095)/4096);
  uint64_t base=pages_alloc_run(pages);
  if(!base)return -8;
  v6_move *moves=(void*)(uintptr_t)base;
  int64_t status=user8(a,moves,b*sizeof(*moves),0)?-998:0;
  for(unsigned i=0;!status&&i<b;++i){
   const char *from=moves[i].from,*to=moves[i].to;
   if(from[255]||to[255]||!path8(from,1)||!path8(to,1))status=-5;
   else status=staging_check147(from,to);
  }
  if(!status&&v6_move_files(m6_volume(),moves,(unsigned)b))status=-1117;
  while(pages)page_free(base+(--pages)*4096u);
  return status;
 }
#endif
 char destination[256];if(string8(a,path,256)||string8(b,destination,256)||!path8(path,1)||!path8(destination,1)||d||e)return -1;
#ifdef ENGINE_M14
 if(c==2)return staging_move147(path,destination);
#endif
 if(c>1)return -1;return file_move143(path,destination,(unsigned)c)?-1:0;}
 case W8_SYS_TRUNCATE:{if(a>=32||!files8[a].live||!files8[a].write)return -1;return file_resize143(file_objects143[files8[a].object],files8[a].position)?-1:0;}
 case W8_SYS_OUTPUT:{
#ifdef ENGINE_M14
  if(c>=5&&c<=8){
#ifdef ENGINE_TRACE_WIN32
   if(c==5)return 1;
   if(b>128||(c==7&&(b&1))||d>1||e>1||user8(a,io8,(unsigned)b,0))return -1;
   /* Frame guest bytes as hex, including line endings, so text cannot
    * inject serial records. Keep ANSI and UTF-16LE payloads distinct. */
   static const char digits[]="0123456789abcdef";
   char out[257];
   for(unsigned i=0;i<b;i++){out[i*2]=digits[io8[i]>>4];out[i*2+1]=digits[io8[i]&15];}
   out[b*2]=0;
   serial_text(c==8?"W8_ETW36 pid=":"W8_DEBUG36 pid=");serial_hex(input8.process_id);
   serial_text(" tid=");serial_hex(thread_token142(current142));
   serial_text(c==8?" E":c==6?" A":" W");serial_text(d?" more":" start");
   serial_text(e?" end ":" next ");serial_text(out);serial_text("\n");
   return (int64_t)b;
#else
   /* No subscriber. Do not copy application diagnostics to the desktop. */
   return c==5?0:-1;
#endif
  }
  if(!a&&!b&&(c==3||c==4)){
#ifdef ENGINE_TRACE_WIN32
   /* Only numeric image size, import descriptor and slot, never guest strings. */
   serial_text("PE_IMPORT36 pid=");serial_hex(input8.process_id);
   serial_text(" size=");serial_hex(d);
   serial_text(" descriptor=");serial_hex(e>>32);
   serial_text(" slot=");serial_hex((uint32_t)e);
   serial_text(c==3?" missing\n":" deferred\n");
#endif
   return 0;
  }
#endif
  if(b>4096||user8(a,io8,(unsigned)b,0))return -1;
#ifdef ENGINE_M14
  /* Console slot 1 is stdout. Runtime diagnostics and stderr are separate. */
  if(child19->msi_child19&&c==1&&!engine_sha256_update(&child19->stdout19,io8,(unsigned)b)){
   child19->output_error19=1;return -1;
  }
#endif
  output8((char*)io8,(unsigned)b);return (int64_t)b;}
 case W8_SYS_THREAD_CREATE:{
  /* Runtime trampoline is required to lie in an executable user mapping. */
  uint64_t*entry=pte8(a,0);if(!entry||!(*entry&1)||(*entry&NX)||d>3||e>0x100000)return -1;
  unsigned slot=1;while(slot<THREADS142&&threads142[slot].state)++slot;if(slot==THREADS142||generation142>=0x3fffffu)return -1;
  thread142*t=threads142+slot;
  uint64_t top=THREAD_STACK142(slot)+0x100000,teb=THREAD_TEB142(slot);
  uint64_t reserve=(d&2)&&e?(e+65535)&~UINT64_C(65535):0x100000;
  uint64_t commit=!(d&2)&&e>16384?(e+4095)&~UINT64_C(4095):16384;
  uint64_t low=top-reserve;
  if(map8(top-commit,commit,3))return -1;
  if(map8(teb,8192,3)){
   for(uint64_t v=top-commit;v<top;v+=4096){
    uint64_t *p=pte8(v,0);free_owned8(*p&UINT64_C(0x000ffffffffff000));account_memory1411(-1,-1);*p=0;--virtual_pages141;
   }
   return -1;
  }
  memset(t,0,sizeof(*t));t->generation=++generation142;
  t->state=(d&1)?T142_SUSPENDED:T142_READY;t->low=low;t->top=top;
  t->committed_stack_low=top-commit;t->teb=teb;
  t->created_time=now8();
  uint64_t id=thread_token142(slot),pid=input8.process_id;
  uint64_t peb=W8_PEB;
  if(user8(teb+0x40,&pid,8,1)||user8(teb+0x30,&teb,8,1)||user8(teb+8,&top,8,1)||user8(teb+16,&t->committed_stack_low,8,1)||user8(teb+0x48,&id,8,1)||user8(teb+0x60,&peb,sizeof(peb),1))return -1;
  t->frame.cs=0x1b;t->frame.ss=0x23;t->frame.rflags=0x202;t->frame.rip=a;t->frame.rsp=top-8;t->frame.rdi=b;t->frame.rsi=c;
  *(uint16_t*)t->fx=0x27f;*(uint32_t*)(t->fx+24)=0x1f80;return (int64_t)id;
 }
 case W8_SYS_PROCESS_CREATE:return d||e?-87:create_process142(a,b,c,0);
 case W8_SYS_PROCESS_STATUS:return process_status142(a,b,(unsigned)c);
 case W8_SYS_PROCESS_CLOSE:return close_process_handle142(a);
 case W8_SYS_PROCESS_ID:{if(a==UINT64_MAX)return input8.process_id;int h=process_handle_slot142(a);if(h<0||spaces142[active_space142]->handles[h].kind!=1)return -1;return spaces142[active_space142]->handles[h].access&0x1400u?(int64_t)process_objects142[spaces142[active_space142]->handles[h].object].pid:-5;}
 case W8_SYS_THREAD_ID:{
  if(b==4&&!d&&!e)return open_local_thread36(a,c);
  if(b==5&&!d&&!e&&c<=UINT32_MAX){
   int t=thread_access_slot36(a,1);
   if(t<0)return t==-5?-5:-6;
   if(!t||(unsigned)t==current142)return -50;
   thread142*victim=threads142+t;
   if(victim->state==T142_EXITED)return -5;
   if((victim->state!=T142_SLEEP&&victim->state!=T142_SUSPENDED&&victim->state!=T142_READY)||
      victim->driver_spin_count1413||victim->driver_fast_mutex_depth1413||
      victim->kernel_apc_count||victim->exiting)return -50;
   registry_thread_exit36((unsigned)t);
   ui_thread_release144(active_space142,(unsigned)t);
   victim->state=T142_EXITED;victim->exit_time=now8();victim->code=(unsigned)c;
   ++spaces142[active_space142]->wait_epoch;
   for(unsigned i=0;i<THREADS142;i++)if(threads142[i].state==T142_PARK){
    threads142[i].state=T142_READY;threads142[i].frame.rax=0;
   }
   refresh_sync_waits142();return 0;
  }
  if(b==3&&!c&&!d&&!e){
   int h=process_handle_slot142(a);
   if(h>=0){
    process_handle142 *cap=spaces142[active_space142]->handles+h;
    if(cap->kind!=2)return -6;
    if(!(cap->access&0x0840u))return -5;
    return (int64_t)process_objects142[cap->object].pid;
   }
   if(a!=UINT64_MAX-1){int n=thread_access_slot36(a,0x840);if(n<0)return n==-5?-5:-6;}
   return (int64_t)input8.process_id;
  }
  if(b==1&&!c&&!d&&!e){
   int target=a==UINT64_MAX-1?(int)current142:thread_access_slot36(a,0);
   if(target<0)return -6;
   private_space142 *space=spaces142[active_space142];
   unsigned i=0;
   while(i<16&&space->thread_duplicates1411[i])++i;
   if(i==16||space->thread_duplicate_serial1411==UINT32_MAX)return -8;
   uint64_t handle=W8_THREAD_DUP_TAG1411|((uint64_t)++space->thread_duplicate_serial1411<<4)|i;
   space->thread_access36[i]=(a&UINT64_C(0xffff000000000000))==W8_THREAD_DUP_TAG1411?
    space->thread_access36[a&15]:UINT32_MAX;
   space->thread_duplicates1411[i]=handle;
   space->thread_duplicate_targets1411[i]=(uint32_t)thread_token142((unsigned)target);
   return (int64_t)handle;
  }
  if(b==2&&!c&&!d&&!e){
   if(process_handle_slot142(a)>=0)return -5;
   int t=a==UINT64_MAX-1?(int)current142:thread_slot142(a);
   return t<0?-6:(int64_t)thread_token142((unsigned)t);
  }
  if(b||c||d||e)return -87;
  if(a==UINT64_MAX-1)return (int64_t)thread_token142(current142);
  int h=process_handle_slot142(a);if(h>=0){process_handle142*cap=spaces142[active_space142]->handles+h;return cap->kind==2?(int64_t)process_objects142[cap->object].primary_id:-1;}int t=thread_access_slot36(a,0x840);return t<0?(t==-5?-5:-6):(int64_t)thread_token142((unsigned)t);
 }
 case W8_SYS_PROCESS_TERMINATE:return terminate_process142(a,(unsigned)b);
 case W8_SYS_SECURITY148:{
#ifdef ENGINE_M14
  if(a==4){
   // One allocator per kernel boot, independent of process and install lifetime.
   static uint64_t next_luid36=UINT64_C(0x100000000);
   if(c||d||e)return -87;
   uint64_t id=__atomic_load_n(&next_luid36,__ATOMIC_RELAXED);
   do{
    if(id==UINT64_MAX)return -1450;
   }while(!__atomic_compare_exchange_n(&next_luid36,&id,id+1,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED));
   return user8(b,&id,sizeof(id),1)?-998:0;
  }
  if(a==2||a==3)return -(int64_t)file_security36(a==2,b,c,d,e,0);
#endif
  if(a>1||d||e||(!a&&(b||c))||(a&&c!=W8_PROFILE_SID_BYTES1411))return -87;
#ifdef ENGINE_M14
  int64_t groups=profile_groups36();if(groups<0)return groups;
  if(a==1){
   /* Serialize the same profile identity across processes and boots. */
   uint8_t sid[W8_PROFILE_SID_BYTES1411];
   profile_sid1411(sid);
   return user8(b,sid,sizeof(sid),1)?-998:0;
  }
  return groups;
#else
  return -50;
#endif
 }
 case W8_SYS_PROCESSES148:{
  /* All Windows processes run in the interactive desktop session. */
  const uint32_t interactive_session=1;
#ifdef ENGINE_M14
  if(b==W8_PROCESS_CONSOLE36)return e?-87:console_operation36(a,c,d);
  if(b==W8_PROCESS_RESTART_GET36)return restart_query36(a,c,d,e);
  if(b==W8_PROCESS_RESTART_SET36)return d||e?-87:restart_register36(a,c);
  if(b==W8_PROCESS_RESTART_CLEAR36){
   memset(&restart_table36[active_space142],0,sizeof(restart_table36[active_space142]));return 0;
  }
  if(b==W8_PROCESS_CLASS36)return e||d>1||c>UINT32_MAX||(!d&&c)?-87:priority_class36(a,(unsigned)c,(unsigned)d);
  if(b==W8_PROCESS_CYCLES36){
   if(!c||d||e)return -87;
   int64_t error=process_self_access1411(a,0x400);
   if(error==-5)error=process_self_access1411(a,0x1000);
   if(error)return error;
   uint64_t cycles=spaces142[active_space142]->scheduled_cycles36+
                   (thread_cycles1411()-thread_enter_cycles1411);
   return user8(c,&cycles,sizeof(cycles),1)?-998:0;
  }
  if(b==W8_PROCESS_PRIORITY_BOOST||b==W8_PROCESS_REPORT_FLAGS){
   if(e||d>1||(!d&&c))return -87;
   int64_t error=process_self_access1411(a,d?0x200u:0x400u);
   if(error)return error;
   private_space142 *space=spaces142[active_space142];
   if(b==W8_PROCESS_REPORT_FLAGS){
    if(c&~UINT64_C(0x20))return -50;
    if(d)space->report_flags=(unsigned)c;
    return space->report_flags;
   }
   if(c>1)return -87;
   if(d){
    space->disable_priority_boost=(unsigned)c;
    if(c)for(unsigned i=0;i<THREADS142;++i)threads142[i].wake_boost=0;
   }
   return space->disable_priority_boost;
  }
  if(b==17)return d||e?-87:process_machine36(a,c,0,0);
  if(b==W8_PROCESS_DUPLICATE36)return e||c>UINT32_MAX||d>UINT32_MAX?-87:duplicate_process36(a,(unsigned)c,(unsigned)d);
  if(b==W8_PROCESS_MACHINE36)return e?-87:process_machine36(a,c,d,1);
  if(b==W8_PROCESS_QUERY_SELF36)return c||d||e?-87:process_self_access1411(a,0x400);
  if(b==18)return c||d||e?-87:process_self_access1411(a,8);
  if(b==19)return d||e?-87:process_memory_counters1411(a,c);
  if(b==W8_PROCESS_SERVICE_NAME147){
   const char *service=spaces142[active_space142]->service_name1411;
   if(c||d||e)return -87;
   if(!*service)return -1063;
   return user8(a,(void*)service,length8(service)+1,1)?-998:0;
  }
  if(b==20)return c||d||e?-87:process_service_connect1411(a);
  if(b==21)return c||d||e?-87:process_service_connection1411(a);
  if(b==22)return d||e?-87:process_service_status1411(a,c);
  if(b==23)return c||d||e?-87:process_service_set_status1411(a);
  if(b==24)return c||d||e?-87:process_service_validate1411(a);
  if(b==25)return d||e?-87:process_service_stop1411(a,c);
  if(b==26)return a||c||d||e?-87:process_service_take_control1411();
  if(b==W8_PROCESS_ACTIVE_CONSOLE1413)return a||c||d||e?-87:(int64_t)interactive_session;
  if(b==W8_PROCESS_CRITICAL_REGION1413){
   if(a>2||c||d||e)return -87;
   thread142 *thread=threads142+current142;
   if(a==2)return thread->critical_region_depth!=0;
   int64_t result=critical_region1413(thread,(unsigned)a);
   if(!result&&a&&!thread->critical_region_depth)dispatch_kernel_apcs1413(thread);
   return result;
  }
#endif
  if(b==15){
   if(e)return -87;
   int slot=a==UINT64_MAX-1?(int)current142:thread_slot142(a);
   if(slot<0||threads142[slot].state==T142_EXITED)return -6;
   uint64_t *page=pte8(c,0);
   if(!page||!(*page&(1|RESERVED141))||(*page&(NX|PAGE_UNCOMMITTED1411)))return -87;
   thread142 *target=threads142+slot;
   if(target->apc_count==THREAD_APCS1411)return -1816;
   unsigned tail=(target->apc_head+target->apc_count)%THREAD_APCS1411;
   target->apcs[tail][0]=c;
   target->apcs[tail][1]=d;
   ++target->apc_count;
   trace_apc1411("queue",(unsigned)slot);
   if(target->alertable&&user_apc_ready1413(target)&&(target->state==T142_SLEEP||target->state==T142_OBJECT)){
    target->alertable=0;
    target->state=T142_READY;
    target->frame.rax=192;
   }
   return 0;
  }
  if(b==16){
   if(c||d||e)return -87;
   thread142 *thread=threads142+current142;
   if(!user_apc_ready1413(thread))return 0;
   unsigned head=thread->apc_head;
   if(user8(a,thread->apcs[head],sizeof(thread->apcs[head]),1))return -998;
   thread->apc_head=(head+1)%THREAD_APCS1411;
   --thread->apc_count;
   trace_apc1411("dequeue",current142);
   return 1;
  }
  if(b==14){
   if(d||e)return -87;
   int slot=a==UINT64_MAX-1?(int)current142:thread_access_slot36(a,0x840);
   if(slot<0)return slot==-5?-5:-6;
   uint64_t cycles=threads142[slot].scheduled_cycles;
   if(slot==(int)current142)cycles+=thread_cycles1411()-thread_enter_cycles1411;
   return user8(c,&cycles,sizeof(cycles),1)?-998:0;
  }
  if(b==12)return c||d||e||f->cs!=0x1b?-87:restore_context1411(f,a,0);
  if(b==11){
   if(d||e)return -87;
   int slot=a==UINT64_MAX-1?(int)current142:thread_access_slot36(a,0x840);
   if(slot<0)return slot==-5?-5:-6;
   const thread142 *thread=threads142+slot;
   uint64_t times[4]={thread->created_time,thread->exit_time,0,
                      thread->scheduled_ticks*UINT64_C(100000)};
   return user8(c,times,sizeof(times),1)?-998:0;
  }
  if(b==10)return d>UINT32_MAX||e>1?-87:signal_and_wait1411(f,a,c,(unsigned)d,(unsigned)e);
  if(b==9){
   if(d>1||e||c>UINT32_MAX||(!d&&c))return -87;
   int slot=a==UINT64_MAX-1?(int)current142:thread_access_slot36(a,d?0x80000000u:0x840);
   if(slot<0)return slot==-5?-5:-6;
   if(d){
    int priority=(int32_t)c;
    if((priority< -2||priority>2)&&priority!= -15&&priority!=15)return -87;
    threads142[slot].priority=priority;
   }
   return threads142[slot].priority+15;
  }
  if(b==8)return d>1||e?-87:thread_context1411(a,c,(unsigned)d);
  if(b==2)return e?-87:open_process148((unsigned)a,(unsigned)c,(unsigned)d);
  if(b==3)return d||e?-87:process_image148(a,c);
  if(b==4)return d||e?-87:read_process_memory1411(a,c);
  if(b==5)return c||d||e?-87:flush_process_instructions1411(a);
  if(b==6)return e?-87:process_job_membership1411(a,c,d);
  if(b==7){
   if(a>UINT32_MAX||!c||d||e)return -87;
   int64_t target=query_process_space1411((unsigned)a);
   if(target<0)return target;
   return user8(c,(void *)&interactive_session,sizeof(interactive_session),1)?-998:0;
  }
  _Static_assert(SPACES142==W8_PROCESS_SNAPSHOT_MAX148,"Process inventory must cover every Windows space");
  if(c||d||e||(b>1&&b!=13))return -87;
  if(b==1){if(string8(a,path,256))return -998;if(!path_content1410(path))return -5;unsigned error=child_image142(path);if(error)return -(int64_t)error;
   const char*name=path;for(unsigned j=0;path[j];++j)if(path[j]=='/')name=path+j+1;char*current=spaces142[active_space142]->image_name148;
   if(current[0]&&!equal8(current,name))return -5;copy8(current,name,64);return 0;
  }w8_process_snapshot148 snapshot={0};
  for(unsigned i=0;i<SPACES142;++i){private_space142*p=spaces142[i];if(!p)continue;process_object142*o=process_objects142+p->object;if(!o->used||!o->live)continue;
   if(b==13&&!equal8(p->input.user_root,input8.user_root))continue;
   w8_process_record148*r=snapshot.records+snapshot.count++;r->pid=o->pid;r->parent=o->parent_pid;
   for(unsigned j=0;j<THREADS142;++j)if(p->threads[j].state&&p->threads[j].state!=T142_EXITED)++r->threads;
   const char*name=p->image_name148;if(!name[0]){name=p->input.source;for(unsigned j=0;p->input.source[j];++j)if(p->input.source[j]=='/')name=p->input.source+j+1;}copy8(r->name,name,sizeof(r->name));
  }return user8(a,&snapshot,sizeof(snapshot),1)?-998:0;
 }
 case W8_SYS_THREAD_LIST:{w8_thread_snapshot result[THREADS142];memset(result,0,sizeof(result));unsigned count=0;for(unsigned i=0;i<THREADS142;++i)if(threads142[i].state&&threads142[i].state!=T142_EXITED){result[i]=(w8_thread_snapshot){threads142[i].teb,(uint32_t)thread_token142(i),threads142[i].state};++count;}return user8(a,result,sizeof(result),1)?-1:(int64_t)count;}
 case W8_SYS_ACCESS:return user_access142(a,b,c)?0:-1;
 case W8_SYS_QUIESCE:for(unsigned i=0;i<THREADS142;++i)if(i!=current142&&threads142[i].state){
#ifdef ENGINE_M14
   registry_thread_exit36(i);
#endif
   if(threads142[i].state!=T142_EXITED)threads142[i].exit_time=now8();threads142[i].state=T142_EXITED;threads142[i].code=(unsigned)a;}return 0;
 case W8_SYS_THREAD_CLOSE:{
  int slot=thread_access_slot36(a,0);if(slot<0)return -1;
  if((a&UINT64_C(0xffff000000000000))==W8_THREAD_DUP_TAG1411)
   spaces142[active_space142]->thread_duplicates1411[a&15]=0;
  else threads142[slot].closed=1;
  return 0;
 }
 case W8_SYS_THREAD_RESUME:{
  if(c||d||e||b>1)return -87;
  if((a&W8_HANDLE_TAG_MASK)==W8_PROCESS_TAG)return b?-50:resume_process_thread142(a);
  int slot=thread_access_slot36(a,2);
  if(slot==-5)return -5;
  if(slot<0||threads142[slot].state==T142_EXITED)return -6;
  thread142 *t=threads142+slot;
  unsigned prior=t->state==T142_SUSPENDED?1+t->suspend_extra:0;
  if(b){
   if((unsigned)slot==current142||(!prior&&t->state!=T142_READY))return -50;
   if(prior>=127)return -87;
   t->suspend_extra=prior;
   t->state=T142_SUSPENDED;
  }else if(prior>1)--t->suspend_extra;
  else if(prior)t->state=T142_READY;
  return prior;
 }
 case W8_SYS_THREAD_STATUS:{if((a&W8_HANDLE_TAG_MASK)==W8_PROCESS_TAG)return process_status142(a,b,2);int slot=a==UINT64_MAX-1?(int)current142:thread_access_slot36(a,0x840);if(slot<0)return slot==-5?-5:-6;thread142*t=threads142+slot;if(b&&user8(b,&t->code,4,1))return -1;return t->state==T142_EXITED?0:259;}
 case W8_SYS_THREAD_BEGIN_EXIT:{
  thread142*t=threads142+current142;if(t->exiting)return 0;unsigned live=0;
  for(unsigned i=0;i<THREADS142;++i)if(threads142[i].state&&threads142[i].state!=T142_EXITED&&!threads142[i].exiting)++live;
  if(live==1)return 1;t->exiting=1;return 0;
 }
 case W8_SYS_THREAD_EXIT:{
#ifdef ENGINE_M14
  registry_thread_exit36(current142);
#endif
  ui_thread_release144(active_space142,current142);threads142[current142].state=T142_EXITED;threads142[current142].exit_time=now8();threads142[current142].code=(unsigned)a;if(!current142){process_object142*o=process_objects142+spaces142[active_space142]->object;o->primary_done=1;o->primary_code=(unsigned)a;wake_process_waiters142();}
  ++spaces142[active_space142]->wait_epoch;for(unsigned i=0;i<THREADS142;++i)if(threads142[i].state==T142_PARK){threads142[i].state=T142_READY;threads142[i].frame.rax=0;}
  refresh_sync_waits142();unsigned live=0;for(unsigned i=0;i<THREADS142;++i)if(threads142[i].state&&threads142[i].state!=T142_EXITED)++live;
  if(!live){threads142[current142].state=T142_READY;return 1;}context8=*f;w8_active=0;w8_escape();break;
 }
 case W8_SYS_SLEEP:case W8_SYS_PARK:{
  unsigned park=f->rax==W8_SYS_PARK;
  if(park){if(e>1)return -1;if(e&&d!=spaces142[active_space142]->wait_epoch)return 0;uint32_t value;if(user8(a,&value,4,0))return -1;if(value!=(uint32_t)b)return 0;}
  uint64_t delay=park?c:a;if(delay>UINT32_MAX)return -1;
  thread142*t=threads142+current142;
  if(!park&&(b>1||c||d||e))return -87;
  t->alertable=!park&&b;
  if(t->alertable&&user_apc_ready1413(t)){t->alertable=0;return 192;}
  sleep_thread36(f,(unsigned)delay,park,a);break;
 }
 case W8_SYS_WAKE:{unsigned woke=0;for(unsigned i=0;i<THREADS142&&woke<b;++i)if(threads142[i].state==T142_PARK&&threads142[i].address==a){threads142[i].state=T142_READY;threads142[i].frame.rax=0;++woke;}return woke;}
 case W8_SYS_EXIT:finish8((unsigned)a);break;
 case W8_SYS_TIME:
  if(a==2){
   uint64_t frequency=m3_performance_frequency();
   if(b&&user8(b,&frequency,sizeof(frequency),1))return -998;
   return (int64_t)m3_performance_counter();
  }
  return a?((int64_t)now8()):(int64_t)(m3_clock_ticks()*W8_CLOCK_QUANTUM_MS);
 case W8_SYS_YIELD:{
  if(a>1||b||c||d||e)return -87;
  if(a){
   refresh_sync_waits142();
   unsigned ready=0;
   uint64_t now=m3_clock_ticks()*10;
   for(unsigned p=0;p<SPACES142&&!ready;++p)if(spaces142[p])
    for(unsigned i=0;i<THREADS142&&!ready;++i){
     if(p==active_space142&&i==current142)continue;
     const thread142 *thread=spaces142[p]->threads+i;
     unsigned state=thread->state;
     ready=state==T142_READY||
      ((state==T142_SLEEP||state==T142_PARK||state==T144_GUI)&&thread->deadline<=now);
    }
   if(!ready)return 0;
  }else snapshot8();
  context8=*f;context8.rax=a;w8_active=0;w8_escape();break;
 }
 case W8_SYS_METADATA:{
  if(a>=32||!files8[a].live||b>1)return -1;file_object143*object=file_objects143[files8[a].object];w8_file_info data;memset(&data,0,sizeof(data));
  if(b){if(!path8(files8[a].path,1)||user8(c,&data,sizeof(data),0))return -1;return file_set_metadata143(object,&data)?-1:0;}
  memcpy(data.time,object->metadata.times,sizeof(data.time));data.attributes=object->metadata.attributes;return user8(c,&data,sizeof(data),1)?-1:0;
 }
 case W8_SYS_INFO:
#ifdef ENGINE_M14
  if(a==W8_INFO_PERFORMANCE36)return d||e?-87:performance_info36(b,c);
  if(a==W8_INFO_APPX36){
   if(c||d||e)return -87;
   return current_manifest36(b);
  }
  if(a==W8_INFO_VOLUME36){
   if(c||d||e)return -87;
   v6_volume *v=m6_volume();
   if(!v||!v->mounted)return -21;
   uint32_t values[]={m6_volume_serial36(),V6_COMPONENT_BYTES36,
                      3u|(v->readonly?0x80000u:0u)};
   return user8(b,values,sizeof(values),1)?-998:0;
  }
#endif
  if(a==W8_INFO_PROCESSOR36)return c||d||e?-87:processor_info36(b,0,1);if(a==W8_INFO_AFFINITY36)return e?-87:affinity36(b,c,d,8);if(a==0)return 1;else if(a==1)return (int64_t)(pages_stats().total_pages*4096);else if(a==2)return (int64_t)((pages_stats().total_pages-pages_stats().current_pages)*4096);else if(a==3)return (int64_t)(v6_capacity(m6_volume())-v6_used(m6_volume()));else if(a==4)return (int64_t)v6_capacity(m6_volume());else if(a==5){v6_volume*v=m6_volume();unsigned free=0;if(v)for(unsigned i=0;i<V6_ENTRIES;++i)if(!v->entries[i].kind)++free;return free;}
#ifdef ENGINE_M14
  else if(a==W8_INFO_SYSTEM_TIMES147&&!c&&!d&&!e){
   uint64_t values[3];m3_system_times(values);
   return user8(b,values,sizeof(values),1)?-998:0;
  }
  else if(a==W8_INFO_CONSOLE_SCANOUT1413&&!b&&!c&&!d&&!e){
#ifdef ENGINE_M9
   extern int graphics9_console_scanout1413(void);
   return graphics9_console_scanout1413();
#else
   return -1;
#endif
  }else if(a==W8_INFO_INSTALL_GENERATION1412&&!b&&!c&&!d&&!e)
   return spaces142[active_space142]->app_generation1410;
#endif
  return -1;
 default:(void)d;return -1;
 }return -1;
}
#ifdef ENGINE_M14
#include "pe32_calls1410.inc"
#include "pe32_seal36.inc"
#endif
trap_frame *w8_trap(trap_frame*f){
 if(!w8_active)return f;
#ifdef ENGINE_M14
 thread142 *spin_thread=threads142+current142;
 if(spin_thread->driver_spin_count1413){
  if(f->vector==32){
   out8(0x20,0x20);
   if(++spin_thread->driver_spin_ticks1413<=4)return f;
   serial_text("M1413_PRIVATE_DRIVER_SPIN_TIMEOUT\n");
   finish8(1460);
  }
  if(f->vector<32){
   serial_text("M1413_PRIVATE_DRIVER_SPIN_CPU_FAULT\n");
   finish8(998);
  }
 }
#endif
 if(f->vector==14){uint64_t address;__asm__ volatile("movq %%cr2,%0":"=r"(address));
#ifdef ENGINE_M14
  if(f->cs==0x3b&&pe32_seal36(f,address))return f;
#endif
  if(!(f->error&1)&&user_range8(address,1)&&!commit141(address,(f->error&2)!=0,(f->error&16)!=0))return f;
  thread142 *thread=threads142+current142;
  if(!(f->error&17)&&address>=thread->low&&address<thread->top){
   uint64_t page=address&~UINT64_C(4095);
   uint64_t next=page+4096;
   uint64_t *above=next<thread->top?pte8(next,0):0;
   /* AMD64 stack probes touch each page before changing RSP. */
   unsigned sequential=above&&(*above&1)&&next<=f->rsp&&f->rsp<thread->top;
   if((address+65536>=f->rsp||sequential)&&!map8(page,4096,3)){
    if(f->cs!=0x3b)update_stack_limit142(thread,f->rsp);
    return f;
   }
  }
 }
 if(f->vector==128){
#ifdef ENGINE_M14
  if(spaces142[active_space142]->compat_x86){
   unsigned api=(uint32_t)f->rax-PE32_GATE_FIRST1410;
#ifdef ENGINE_TRACE_WIN32
   /* Development diagnostics: retain numeric outcomes only, never pointer contents. */
   unsigned slot36=api;
   if(slot36>=EXT_SELECTOR36&&slot36<EXT_SELECTOR36+256u)slot36=EXT_FIRST36+slot36-EXT_SELECTOR36;
   unsigned trace36=!spaces142[active_space142]->seal_mask36&&
     slot36<sizeof(pe32_kernel1410)/sizeof(*pe32_kernel1410);
#ifdef ENGINE_TRACE_FILE_OPERATIONS
   if(trace36){
    switch(slot36){
    case X86_COPYFILE36:case X86_MOVE36:case X86_MOVEEX36:
    case X86_MOVE_A36:case X86_MOVEEX_A36:case X86_CREATE_FILE1410:
    case X86_CREATE_A26:case X86_DELETE36:case X86_DELETE_A36:
    case X86_GETATTR36:case X86_SETATTR36:case X86_MKDIR36:break;
    default:trace36=0;
    }
   }
#endif
   if(trace36){
    serial_text("WIN32_ENTER pid=");serial_hex(input8.process_id);
    serial_text(" api=");serial_text(pe32_kernel1410[slot36].name);serial_text("\n");
   }
#endif
   f->rax=dispatch_pe321410(f);
#ifdef ENGINE_TRACE_WIN32
   if(trace36){
    serial_text("WIN32_RETURN pid=");serial_hex(input8.process_id);
    serial_text(" api=");serial_text(pe32_kernel1410[slot36].name);
    serial_text(" result=");serial_hex((uint32_t)f->rax);
    serial_text(" last=");serial_hex(spaces142[active_space142]->compat_error[current142]);
    serial_text("\n");
   }
#endif
   if(spaces142[active_space142]->seal_mask36&&api<sizeof(pe32_kernel1410)/sizeof(*pe32_kernel1410)){
    switch(api){
    case X86_CREATE_FILE1410:case X86_CREATE_A26:case X86_WRITE1410:
    case X86_MKDIR36:case X86_SETATTR36:case X86_GETATTR36:case X86_DELETE36:
    case X86_EVENT24:case X86_EVENT_A36:case X86_RESET24:case X86_SET24:
    case X86_THREAD24:case X86_WAIT24:case X86_WAIT_MANY36:case X86_CRT_BEGIN36:
    case X86_ALLOC22:case X86_GET_ERROR1410:case X86_SET_ERROR1410:
    case X86_FORMAT_W36:case X86_FORMAT_A36:case X86_VCLEAR36:case X86_EOF36:
     /* LastError is meaningful only where the API contract says so. */
     serial_text("PE32_RESULT36 api=");serial_text(pe32_kernel1410[api].name);
     serial_text(" result=");serial_hex((uint32_t)f->rax);
     serial_text(" last=");serial_hex(spaces142[active_space142]->compat_error[current142]);
     serial_text("\n");break;
    default:break;
    }
   }
   return f;
  }
#endif
  f->rax=(uint64_t)dispatch8(f);return f;
 }
 if(f->vector==32){out8(0x20,0x20);if(++quantum8<1)return f;context8=*f;w8_active=0;w8_escape();}
 uint64_t fault_address;__asm__ volatile("movq %%cr2,%0":"=r"(fault_address));
 thread142 *thread=threads142+current142;
 serial_text("M8_PROCESS_FAULT vector=");serial_hex(f->vector);
 serial_text(" rip=");serial_hex(f->rip);
 serial_text(" address=");serial_hex(fault_address);
#ifdef ENGINE_M14
 if(thread->exception_depth||thread->stack_guarantee){
  serial_text(" tid=");serial_hex(thread_token142(current142));
  serial_text(" rsp=");serial_hex(f->rsp);
  serial_text(" error=");serial_hex(f->error);
  serial_text(" stack_low=");serial_hex(thread->low);
  serial_text(" exception_low=");serial_hex(thread->exception_stack);
  serial_text(" depth=");serial_hex(thread->exception_depth);
  uint64_t stack_word;
  if(!user8(f->rsp,&stack_word,sizeof(stack_word),0)){
   serial_text(" stack_word=");serial_hex(stack_word);
  }
  for(unsigned n=0;n<thread->exception_depth;++n){
   w8_exception_record142 record;
   uint64_t location=thread->exception_packets[n]+offsetof(w8_exception_packet142,record);
   if(user8(location,&record,sizeof(record),0))break;
   serial_text(" parent_code=");serial_hex(record.code);
   serial_text(" parent_ip=");serial_hex(record.address);
   if(record.code==0xe06d7363u&&record.count==4){
    serial_text(" parent_throw_info=");serial_hex(record.arguments[2]);
    serial_text(" parent_throw_image=");serial_hex(record.arguments[3]);
   }
  }
 }
#else
 (void)thread;
#endif
 serial_text("\n");
#ifdef ENGINE_M14
 if(f->cs==0x3b&&pe32_deliver_exception1410(f,fault_address))return f;
#endif
 if(f->cs!=0x3b&&(f->vector==14||f->vector==6||f->vector==0)&&enter_exception142(f,fault_address))return f;
 copy8(info8.message,"The Windows process stopped after an unsupported operation or memory fault.",sizeof(info8.message));info8.state=3;info8.status=exception_code1411(f,fault_address);w8_active=0;w8_escape();
}
