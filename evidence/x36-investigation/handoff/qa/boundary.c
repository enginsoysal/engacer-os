/* Host boundary for X36.9. Only a RAM block device, kernel pages, user copies
   and the final handoff to a task are simulated. No guest program runs. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/windows8.h>
#include <engine/wintxn147.h>
#include <engine/storage/volume6.h>
#define ROOT WIN_PRODUCT_BASE147 CODE
#define CODE "{BB188DEB-1743-47C4-B383-F7C9F182C111}"
#define USER "/Users/Field"
#define SOURCE USER "/Downloads/review.msi"
#define INSTALLER ROOT "/.Engacer/Installer.exe"
#define MARKER ROOT "/.Engacer/Standalone.bin"
#define SLOTS 40000u
static unsigned char disk[SLOTS][V6_PAGE];
static unsigned read_blocks(void *ctx,uint64_t lba,void *buf,unsigned len){
 if(lba>=SLOTS||len>V6_PAGE)abort();
 memcpy(buf,disk[lba],len);return 0;
}
static unsigned write_blocks(void *ctx,uint64_t lba,void *buf,unsigned len){
 if(lba>=SLOTS||len>V6_PAGE)abort();
 memcpy(disk[lba],buf,len);return 0;
}
static unsigned flush_blocks(void *ctx){return 0;}
static v6_volume vol={.blocks=SLOTS,.read=read_blocks,.write=write_blocks,.flush=flush_blocks};
static v6_volume *m6_volume(void){return &vol;}
typedef struct {
 char setup_id1412[33],named_owner1410[65],app_id1410[39];
 unsigned setup_published1412,image_pin148;
 uint64_t app_generation1410;
} private_space142;
static private_space142 space,*spaces142[]={&space};
static unsigned active_space142,pending,cancelled,failed_launch,attempts,x86,logged;
static w8_info info,*root_info142=&info;
static w8_mailbox input8;
static unsigned char io8[4096];
static unsigned pages;

static page_stats pages_stats(void){return (page_stats){.total_pages=65536,.current_pages=pages};}
static uintptr_t page_alloc(void){pages++;return (uintptr_t)calloc(1,V6_PAGE);}
static void page_free(uintptr_t p){
 if(!pages--)abort();
 for(unsigned i=0;i<V6_PAGE;i++)if(((unsigned char*)p)[i])abort();
 free((void*)p);
}
static unsigned mail;
static int user8(uint64_t a,void *out,unsigned n,int mode){
 if(!a||!out)return 1;
 if(!mode){memcpy(out,(void*)(uintptr_t)a,n);return 0;}
 if(a<W8_MAILBOX||a-W8_MAILBOX+n>sizeof(input8))return 1;
 mail++;return 0;
}
unsigned w8_pending(void){return pending;}
void w8_cancel(void){pending=0;cancelled++;}
#define serial_text observed_text
static void observed_text(const char*s){if(strstr(s,"1117"))logged++;}
/* PRODUCTION_BEFORE */
static char seen_alias[256],seen_args[8192],seen_source[256],seen_user[256],seen_root[256];
static unsigned seen_command;
static unsigned launch142(unsigned command,const char*source,const char*root,const char*user,
                          const char*arguments,unsigned component,const char*alias,unsigned compat_x86){
 attempts++;
 if(component||pending||!source||!root||!user||!arguments||strlen(arguments)>=sizeof(seen_args))abort();
 if(failed_launch)return V6_FULL;
 strcpy(seen_alias,alias?alias:"");
 strcpy(seen_args,arguments);
 strcpy(seen_source,source);strcpy(seen_root,root);strcpy(seen_user,user);
 seen_command=command;x86=compat_x86;
 memset(&input8,0,sizeof(input8));
 input8.command=command;input8.process_id=info.job_id147=891;
 copy8(input8.source,source,sizeof(input8.source));
 copy8(input8.user_root,user,sizeof(input8.user_root));
 copy8(input8.product_root,root,sizeof(input8.product_root));
 copy8(input8.arguments,arguments,sizeof(input8.arguments));
 copy8(input8.windows_root,alias?alias:"C:\\Program Files",sizeof(input8.windows_root));
 if(app_generation1410(root,0,&space.app_generation1410))abort();
 init_app_owner1410(&space,root,user);
 pending=1;
 return 0;
}
/* PRODUCTION_AFTER */


