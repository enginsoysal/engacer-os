#include <engine/winexe148.h>
/* Native frontend for the bounded original Windows-console compatibility profile. */
#define PRODUCT_ROOT8 "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
enum {PREVIEW8=12000,INSTALL8,REMOVE8,CONFIRM8,BACK8,INFO8,ZIP8,EXTRACT8,CANCEL8,OUTPUT_PREV8,OUTPUT_NEXT8,LICENSE8,INSPECT141,CHOOSE_MSI147,DETAILS_MSI147,STAGE18,DROP18,EXECUTE36,GUI144=12100,PRODUCT_ROW147=12200,PRODUCTS147=12208,PRODUCT_MORE147=12209,RUN_PRODUCT1410=12301,REPAIR_PRODUCT1410=12302,UPDATE_PRODUCT1410=12303,ADD_DEPENDENCY1412=12304,VIEW_DEPENDENCIES1412=12305,ADVANCED_INSTALL1412=12306,CONTEXT_DEPENDENCY1412=12307,RESOLVE_DEPENDENCY1412=12308,DOWNLOAD_DEPENDENCY1412=12309,EXE_FINISH_REMOVE1412=12310,APPLY_MSP1412=12311,REVIEW_BOOTSTRAP1412=12312,NEXT_TASK142=12313,UPDATE_SETUP_ROW1412=12320};
extern const char windows8_licenses[];
static unsigned installed8(void){
 static uint64_t generation=UINT64_MAX;static unsigned valid;
 v6_volume*v=m6_volume();if(generation!=v->generation){generation=v->generation;const v6_entry*e=entry(PRODUCT_ROOT8 "/product.bin");valid=e&&e->kind==1&&!v6_verify(v,PRODUCT_ROOT8 "/product.bin");}
 return valid;
}
static unsigned removal_completion147(void){static uint64_t generation=UINT64_MAX;static unsigned present;v6_volume*v=m6_volume();if(generation!=v->generation){generation=v->generation;char path[256];present=win_product_completion147(path,sizeof(path),PRODUCT_ROOT8)&&entry(path)!=0;}return present;}
static unsigned component_update1412(const application *app){
 const w8_install_target1412 *target=&app->maintenance_target1412;
 return target->command==W8_UPDATE1410&&!win_product_root147(target->root);
}
static const char* selected_root147(const application*a){
 if(component_update1412(a))return a->maintenance_target1412.root;
 return a->msi147.ready?a->msi147.root:"";
}
static void append_dependency1412(char *out,unsigned capacity,const w8_dependency_request1412 *request){
 char suffix[40];
 copy(suffix,request->machine==0x8664?" (x64 ":" (x86 ",sizeof(suffix));
 if(w8_direct_import13(request))copy(suffix," (x64, required import",sizeof(suffix));
 else for(unsigned i=0;i<4;++i){
  char number[24];decimal(number,request->version[i]);
  if(i)append(suffix,".",sizeof(suffix));
  append(suffix,number,sizeof(suffix));
 }
 append(suffix,")",sizeof(suffix));
 unsigned used=length(out),space=length(suffix)+1;
 if(used+space>=capacity)return;
 unsigned available=capacity-used-space;
 if(length(request->component)<=available)append(out,request->component,capacity);
 else if(available>3){
  unsigned limit=available-3;
  while(limit&&((unsigned char)request->component[limit]&0xc0u)==0x80u)--limit;
  copy(out+used,request->component,limit+1);
  append(out,"...",capacity);
 }
 append(out,suffix,capacity);
}
static unsigned saved_dependency1412(const application *app,w8_dependency_request1412 *request){
 char user[256];
 root_path(user,"");
 unsigned n=length(user);
 if(n&&user[n-1]=='/')user[n-1]=0;
 return !w8_saved_dependency1412(selected_root147(app),user,request);
}
static void show_saved_dependency1412(application *app){
 w8_dependency_request1412 request;
 if(saved_dependency1412(app,&request)){
  copy(app->notice,"Saved dependency request: ",sizeof(app->notice));
  append_dependency1412(app->notice,sizeof(app->notice),&request);
 }else{
  char user[256];
  root_path(user,"");
  unsigned n=length(user);
  if(n&&user[n-1]=='/')user[n-1]=0;
  w8_bootstrap_msi1412 bootstrap;
  if(!w8_saved_bootstrap1412(selected_root147(app),user,&bootstrap))
   copy(app->notice,"This app has a saved MSI request from its setup helper.",sizeof(app->notice));
 }
}
static unsigned exe_front_record148(exe_record148*r){char owner[256];root_path(owner,"");unsigned n=length(owner);if(n&&owner[n-1]=='/')owner[n-1]=0;return w8_exe_record148(owner,r);}
static unsigned exe_front_select148(application*a){exe_record148 r;if(!exe_front_record148(&r)||r.state==EXE148_REMOVED)return 0;win_review147*v=&a->msi147;memset(v,0,sizeof(*v));v->selected=2;v->ready=1;v->profile=W8_PROFILE_EXE148;v->files=4;v->shortcuts=2;for(unsigned i=0;i<4;++i)v->total_bytes+=exe_payloads148[i].bytes;copy(v->root,EXE148_ROOT,256);copy(v->product,"SumatraPDF",96);copy(v->version,"3.6.1",32);copy(v->publisher,"Krzysztof Kowalczyk",96);copy(v->code,EXE148_CODE,40);memcpy(v->digest,r.source_sha,32);copy(a->path,EXE148_ROOT "/SumatraPDF.exe",256);a->calc_error=a->number=a->offset=0;a->notice[0]=0;show_saved_dependency1412(a);return 1;}
static unsigned product_state147(const application*a,unsigned completion){
 /* During component review the MSI product code can also belong to a
    standalone installation. Never offer maintenance of that other app. */
 if(!a->msi147.ready||(a->msi147.selected==1&&a->maintenance_target1412.command==W8_INSTALL))return 0;
 if(a->msi147.selected==1&&(!a->msi147.ready||(a->msi147.profile&W8_PROFILE_SETUP1412)))return 0;if(equal(selected_root147(a),EXE148_ROOT)){exe_record148 r;return exe_front_record148(&r)&&(completion?(r.state!=EXE148_INSTALLED&&r.state!=EXE148_REMOVED):r.state==EXE148_INSTALLED);}const char*root=selected_root147(a);if(equal(root,PRODUCT_ROOT8))return completion?removal_completion147():installed8();char path[256];if(completion){if(!win_product_completion147(path,256,root))return 0;}else{copy(path,root,256);append(path,"/product.bin",256);}const v6_entry*e=entry(path);return e&&e->kind==1;}
/* Inventory metadata is display-only. The service validates the full journal
 * and immutable source before obtaining an effect; a header grants no authority. */
static unsigned product_header147(const char*root,win_tx_header147*h,unsigned verify){
 char path[256],owner[256];root_path(owner,"");unsigned n=length(owner);if(n&&owner[n-1]=='/')owner[n-1]=0;
 const char*tail[]={"/.EngacerMSI/transaction.bin",WIN_TX_READY1412,"/product.bin","/.EngacerMSI/staging.bin",0};for(unsigned i=0;i<5;++i){if(i==4){if(!win_product_completion147(path,256,root))return 0;}else{copy(path,root,256);append(path,tail[i],256);}const v6_entry*e=entry(path);if(!e)continue;unsigned got=0;if(e->kind!=1||e->size>WIN_TX_LIMIT147||v6_read(m6_volume(),path,0,h,sizeof(*h),&got)||got!=sizeof(*h)||!win_tx_header_shape147(h,(unsigned)e->size)||!win_tx_bound147(h,root,owner,0)||(verify&&v6_verify(m6_volume(),path)))return 0;return 1;}return 0;
}
static unsigned inventory_product147(unsigned requested,char root[256],win_tx_header147*h){
 v6_volume*v=m6_volume();unsigned found=0;for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*e=v->entries+i;if(!e->kind)continue;char candidate[256];candidate[0]=0;
  if(e->kind==2&&win_product_root147(e->path))copy(candidate,e->path,256);
  else if(e->kind==1){unsigned base=sizeof(WIN_PRODUCT_DONE_BASE147)-1;if(length(e->path)==base+38+5&&!memcmp(e->path,WIN_PRODUCT_DONE_BASE147,base)&&equal(e->path+base+38,".done")){char code[40];memcpy(code,e->path+base,38);code[38]=0;if(win_product_make147(candidate,256,code)&&entry(candidate))candidate[0]=0;}}
  if(candidate[0]&&product_header147(candidate,h,0)){if(found++==requested){copy(root,candidate,256);return 1;}}
 }return 0;
}
static unsigned inventory_component1412(const char *owner,unsigned requested,char root[256],win_tx_header147 *header){
 if(!win_product_root147(owner))return 0;
 const unsigned owner_bytes=WIN_PRODUCT_ROOT_BYTES147;
 const unsigned root_bytes=owner_bytes+sizeof(WIN_COMPONENT_DIR1412)-1+38;
 unsigned found=0;
 const v6_volume *volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *file=volume->entries+i;
  if(!file->kind||length(file->path)<root_bytes||memcmp(file->path,owner,owner_bytes))continue;
  unsigned done=file->kind==1&&length(file->path)==root_bytes+5&&equal(file->path+root_bytes,".done");
  if(!done&&(file->kind!=2||length(file->path)!=root_bytes))continue;
  char candidate[256],app[39];memcpy(candidate,file->path,root_bytes);candidate[root_bytes]=0;
  if(!win_component_owner1412(candidate,app,0)||(done&&entry(candidate)))continue;
  if(product_header147(candidate,header,0)&&found++==requested){copy(root,candidate,256);return 1;}
 }
 return 0;
}
static unsigned inventory_setup147(const char *owner,unsigned index,char stage[256]){
 char prefix[256],user[256];
 copy(prefix,owner,sizeof(prefix));append(prefix,"/.Engacer/Setup/",sizeof(prefix));
 root_path(user,"");unsigned size=length(user);
 if(size&&user[size-1]=='/')user[size-1]=0;
 const unsigned n=length(prefix);
 const v6_volume *volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *file=volume->entries+i;
  if(file->kind!=2||length(file->path)!=n+32||memcmp(file->path,prefix,n)||
     !w8_published_setup_path1412(file->path,owner,user))continue;
  if(!index--){copy(stage,file->path,256);return 1;}
 }
 return 0;
}
static unsigned dependency_row147(const char *owner,unsigned index,char path[256],win_tx_header147 *header){
 if(inventory_component1412(owner,index,path,header))return 1;
 unsigned components=0;
 while(components<index&&inventory_component1412(owner,components,path,header))++components;
 return inventory_setup147(owner,index-components,path)?2:0;
}
/* Desktop examples only. This never grants MSI admission. */
static unsigned archive_examples147(const char *root,const uint8_t *digest){
 static const uint8_t legacy[32]={0x6d,0xc8,0x22,0x56,0x9e,0x77,0x7d,0x9a,0x3e,0xcd,0x5f,0xfc,0xbc,0x22,0xb5,0x56,0x00,0xaf,0x87,0xe6,0xc5,0xd9,0x81,0x0a,0x64,0xe8,0x56,0x6c,0xf5,0xa4,0xaf,0x9f};
 return equal(root,PRODUCT_ROOT8)&&!memcmp(legacy,digest,32);
}
static unsigned select_product_root147(application *a,const char *root){
 win_tx_header147 h;
 if(!product_header147(root,&h,1))return 0;
 win_review147*r=&a->msi147;memset(r,0,sizeof(*r));r->selected=2;r->ready=1;r->profile=W8_PROFILE_GENERIC147;if(archive_examples147(root,h.source_sha))r->profile|=W8_PROFILE_LEGACY147;r->files=h.files;r->registry=h.registry;r->shortcuts=h.links;copy(r->root,root,256);copy(r->product,h.product,96);copy(r->version,h.version,32);copy(r->publisher,h.publisher,96);copy(r->code,h.code,40);memcpy(r->digest,h.source_sha,32);a->calc_error=0;a->offset=0;a->number=0;a->notice[0]=0;show_saved_dependency1412(a);return 1;}
static unsigned select_product147(application *a,unsigned index){
 char root[256];win_tx_header147 h;
 unsigned found=a->calc_error==3?inventory_component1412(selected_root147(a),index,root,&h):
                                  inventory_product147(index,root,&h);
 return found&&select_product_root147(a,root);
}
static w8_install_target1412 context_dependency1412;
static uint64_t context_dependency_window1412;
static unsigned windows_context_dependency1412(application *app,uint64_t token,unsigned command){
 if(app->calc_error!=2||command<PRODUCT_ROW147||command>=PRODUCTS147||(w8_pending()&&!w8_parallel_apps()))return 0;
 char root[256],user[256];win_tx_header147 header;
 if(!inventory_product147(app->offset+command-PRODUCT_ROW147,root,&header))return 0;
 char journal[256];copy(journal,root,sizeof(journal));append(journal,"/product.bin",sizeof(journal));
 if(!entry(journal))return 0;
 root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
 if(w8_capture_install_target1412(W8_INSTALL,root,user,&context_dependency1412))return 0;
 context_dependency_window1412=token;
 return 1;
}
static unsigned windows_run_path1410(const application *app,const char *path){
 const char *root=selected_root147(app);
 unsigned n=length(root);
 if(!app->msi147.ready||!win_product_root147(root)||
    length(path)<n||memcmp(path,root,n)||(path[n]&&path[n]!='/'))return 0;
 if(path[n]=='/'&&path[n+1]=='.'){
  if(equal(path+n,"/.Engacer")||equal(path+n,"/.Engacer/Setup"))return 1;
  char user[256];root_path(user,"");unsigned size=length(user);
  if(size&&user[size-1]=='/')user[size-1]=0;
  return w8_published_setup_path1412(path,root,user);
 }
 return 1;
}
static unsigned windows_run_installed1410(application *app,const char *path,const char *args){
 if(!windows_run_path1410(app,path)||!product_state147(app,0)||
    ui12_file_natural(ui12_file_extension(file_basename11(path)),"exe"))return 0;
 const v6_entry *image=entry(path);
 if(!image||image->kind!=1||v6_verify(m6_volume(),path))return 0;
 win_tx_header147 header;
 const char *alias=EXE148_ALIAS;
 if(!(app->msi147.profile&W8_PROFILE_EXE148)){
  if(!product_header147(selected_root147(app),&header,1))return 0;
  alias=header.alias;
 }
 char user[256];root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
 if(w8_start_app_args147(path,selected_root147(app),user,alias,args))return 0;
 app->offset=0;return 1;
}
static void confirm_maintenance1412(application *app,unsigned command,unsigned page){
 char user[256];root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
 if(w8_capture_install_target1412(command,selected_root147(app),user,&app->maintenance_target1412)){
  notice(app,"The installation record could not be checked.");
  return;
 }
 if(command==W8_UPDATE1410)
  memcpy(app->maintenance_target1412.source_digest,app->msi147.digest,
         sizeof(app->maintenance_target1412.source_digest));
 app->number=page;
}
static unsigned dependency_review1412(const application *app){
 return app->maintenance_target1412.command==W8_INSTALL;
}
static void cancel_assistance13(application *app){
 if(!dependency_review1412(app))return;
 char root[256];copy(root,app->maintenance_target1412.root,sizeof(root));
 memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));
 memset(&app->msi147,0,sizeof(app->msi147));
 app->number=app->calc_error=app->offset=app->entered=0;
 app->path[0]=0;
 if(equal(root,EXE148_ROOT))exe_front_select148(app);
 else select_product_root147(app,root);
 notice(app,"Cancelled. Nothing was installed.");
}
static unsigned review_source147(application*a){
 const v6_entry*e=entry(a->path);win_review147*r=&a->msi147;
 return e&&e->kind==1&&e->size==r->source_size&&e->first==r->source_first&&e->crc==r->source_crc;
}
static void repair_source1412(char cached[256],const char *root){
 copy(cached,root,256);append(cached,"/" WIN_TX_MSIX_CACHE1412,256);
 if(!entry(cached)){copy(cached,root,256);append(cached,"/.EngacerMSI/source.msi",256);}
}
static unsigned advanced_install1412(application *app){
 return app->msi147.selected==1&&app->msi147.ready&&
        (app->msi147.profile&(W8_PROFILE_GENERIC147|W8_PROFILE_SETUP1412|W8_PROFILE_FRAMEWORK1412))&&
        !app->maintenance_target1412.command&&review_source147(app);
}
static unsigned installed_owner1412(unsigned index,char root[256],win_tx_header147 *header){
 for(unsigned item=0;inventory_product147(item,root,header);++item){
  char journal[256];copy(journal,root,sizeof(journal));append(journal,"/product.bin",sizeof(journal));
  if(entry(journal)&&index--==0)return 1;
 }
 return 0;
}
static unsigned update_ready1410(application *app){
 const win_review147 *review=&app->msi147;
 if(review->selected!=1||!review->ready||(review->profile&W8_PROFILE_EXE148)||
    !(review->profile&(W8_PROFILE_GENERIC147|W8_PROFILE_APPX1412|W8_PROFILE_FRAMEWORK1412))||!review_source147(app)||!product_state147(app,0))return 0;
 char cache[256];
 copy(cache,selected_root147(app),256);append(cache,"/" WIN_TX_MSIX_CACHE1412,256);
 unsigned appx=review->profile&(W8_PROFILE_APPX1412|W8_PROFILE_FRAMEWORK1412);
 if(!!entry(cache)!=!!appx)return 0;
 if(appx&&!!(appx&W8_PROFILE_FRAMEWORK1412)==!!win_product_root147(selected_root147(app)))return 0;
 win_tx_header147 current;
 return product_header147(selected_root147(app),&current,0)&&equal(current.code,review->code)&&
        memcmp(review->digest,current.source_sha,32);
}
static unsigned patch_ready1412(const application *app){
 const w8_info *info=w8_current();
 const w8_install_target1412 *ticket=&app->maintenance_target1412;
 return app->msi147.selected==2&&ticket->command==W8_UPDATE1410&&
        equal(selected_root147(app),ticket->root)&&app->msi147.job==info->job_id147&&
        info->status==50&&(info->profile147&W8_PROFILE_MSP1412);
}
static unsigned windows_appx_extension1412(const char*extension){
 return !ui12_file_natural(extension,"msix")||!ui12_file_natural(extension,"appx");
}
static unsigned windows_choose_source147(application*a,const char*path){
 char owner[256];root_path(owner,"");unsigned n=length(owner);const v6_entry*e=entry(path);
 const char*extension=ui12_file_extension(file_basename11(path));unsigned is_msi=!ui12_file_natural(extension,"msi"),is_exe=!ui12_file_natural(extension,"exe");
 if(!n||memcmp(path,owner,n)||!e||e->kind!=1||!e->size||(!is_msi&&!is_exe&&!windows_appx_extension1412(extension))||e->size>(is_msi?WIN_MSI_FILE_MAX147:is_exe?64u*1024u*1024u:WIN_MSI_SOURCE_MAX1412))return 0;
 if(a->maintenance_target1412.command==W8_INSTALL&&a->maintenance_target1412.setup_id[0]){
  if(!is_exe)return 0;
  a->calc_error=0;
 }
 memset(&a->msi147,0,sizeof(a->msi147));a->msi147.selected=1;copy(a->path,path,256);a->number=0;a->offset=0;return 1;
}
static uint64_t dependency_download1412,dependency_download_owner1412;
static w8_install_target1412 dependency_download_ticket1412;

static void finish_dependency_download1412(uint64_t token,const download7_info *result){
 if(token!=dependency_download1412)return;
 dependency_download1412=0;
 desktop_window *window=desktop_lookup(&model,dependency_download_owner1412);
 if(!window||window->app!=WINDOWS8)return;
 application *app=&apps[window-model.windows];
 const w8_install_target1412 *ticket=&dependency_download_ticket1412;
 if(app->msi147.selected!=2||!equal(selected_root147(app),ticket->root))return;
 w8_install_target1412 current;
 if(result->state!=DOWNLOAD7_DONE){
  notice(app,"Download did not finish. Choose Resolve dependency to use a local installer.");
 }else if(w8_capture_install_target1412(W8_INSTALL,ticket->root,ticket->user,&current)||
          current.generation!=ticket->generation){
  notice(app,"The installation changed. The downloaded MSI is in Downloads.");
 }else if(windows_choose_source147(app,result->path)){
  app->maintenance_target1412=*ticket;
  notice(app,"Download complete. Review the MSI for this app before installing.");
 }else{
  notice(app,"The downloaded file could not be opened as an MSI.");
 }
 invalidate(window->bounds);
}
static void review_capture147(application*a,const w8_info*i){
 win_review147*r=&a->msi147;if(!r->waiting)return;
 if(i->job_id147!=r->job){r->waiting=r->ready=0;notice(a,"Another task replaced this review. Review the installer again.");return;}
 if(i->state==1)return;
 unsigned automatic=r->waiting==2;r->waiting=0;r->ready=0;
 if(w8_has_framework_review1412(i->job_id147)){a->entered=1;a->offset=0;}
 if(windows_appx_extension1412(ui12_file_extension(file_basename11(a->path)))&&!(i->profile147&(W8_PROFILE_APPX1412|W8_PROFILE_FRAMEWORK1412))){
  notice(a,review_source147(a)&&i->message[0]?i->message:"The package changed during review. Review it again.");
  return;
 }
 if(i->state==2&&!i->status&&!i->code[0]&&!ui12_file_natural(ui12_file_extension(file_basename11(a->path)),"exe")){
  if((i->profile147&W8_PROFILE_SETUP1412)&&review_source147(a)&&!win_tx_zero147(i->source_sha147,32)){
   r->ready=1;r->profile=W8_PROFILE_SETUP1412;
   memcpy(r->digest,i->source_sha147,32);
   copy(r->product,i->product,sizeof(r->product));r->root[0]=0;
   if(a->maintenance_target1412.command==W8_INSTALL&&a->maintenance_target1412.setup_id[0])
    a->number=1;
  }
  notice(a,i->message);return;
 }
 if(!review_source147(a)){notice(a,"The package changed during review. Review it again.");return;}
 if(i->state!=2||i->status){
  notice(a,i->message[0]?i->message:"Review failed. No installation was started.");
  return;
 }
 if(!win_product_make147(r->root,sizeof(r->root),i->code)){
  notice(a,"The installer does not identify a valid product. No installation was started.");return;
 }
 if(a->maintenance_target1412.bootstrap&&memcmp(i->source_sha147,a->maintenance_target1412.source_digest,32)){
  notice(a,"The saved setup MSI changed during review.");return;
 }
 unsigned nonzero=0;for(unsigned k=0;k<32;++k)nonzero|=i->source_sha147[k];if(!nonzero){notice(a,"The review did not return a verified source digest. No installation was started.");return;}
 memcpy(r->digest,i->source_sha147,32);r->profile=i->profile147&~W8_PROFILE_LEGACY147;
 if((r->profile&W8_PROFILE_GENERIC147)&&archive_examples147(r->root,r->digest))r->profile|=W8_PROFILE_LEGACY147;
 r->files=i->files;r->total_bytes=i->total_bytes;
 r->registry=i->registry147;r->shortcuts=i->shortcuts147;r->features=i->features147;
 copy(r->product,i->product,sizeof(r->product));copy(r->version,i->version,sizeof(r->version));copy(r->publisher,i->publisher,sizeof(r->publisher));copy(r->code,i->code,sizeof(r->code));r->ready=1;
 if(r->profile&W8_PROFILE_FRAMEWORK1412){notice(a,"Framework reviewed. In Advanced options, choose its owning app.");return;}
 if(automatic&&(r->profile&(W8_PROFILE_GENERIC147|W8_PROFILE_LEGACY147))&&
    !entry(r->root)&&!product_state147(a,0)&&!product_state147(a,1))a->number=1;
 notice(a,r->profile&(W8_PROFILE_LEGACY147|W8_PROFILE_GENERIC147|W8_PROFILE_EXE148|W8_PROFILE_APPX1412)?"Installer reviewed. You can now confirm installation.":"Installer reviewed. Installation of this package is not enabled yet; no files were installed.");
}
static unsigned action_windows8(desktop_window*,application*,uint64_t,unsigned);
static void init_windows8(application*app,uint64_t token){
 memset(&app->msi147,0,sizeof(app->msi147));
 app->number=0;app->offset=0;app->entered=0;
 int width=(int)model.width-80;if(width>940)width=940;int height=(int)model.height-120;if(height>730)height=730;
 desktop_place(&model,token,(desktop_rect){((int)model.width-width)/2,35,width,height});
 if(!app->path[0])return;
 if(!windows_choose_source147(app,app->path)){
  const v6_entry*e=entry(app->path);
  notice(app,!e||e->kind!=1?"Installer file unavailable.":!e->size?"The installer is empty.":
         e->size>WIN_MSI_FILE_MAX147?"MSI files must be smaller than 4 GiB.":"Choose a supported installer in your own folders.");
  return;
 }
 desktop_window*w=desktop_lookup(&model,token);
 if(w&&!ui12_file_natural(ui12_file_extension(file_basename11(app->path)),"msi")){
  action_windows8(w,app,token,PREVIEW8);
  /* Only a successful review of this job may open the confirmation. */
  if(app->msi147.waiting)app->msi147.waiting=2;
 }
}
static void draw_windows8(desktop_window*w,application*app,uint64_t token){
 if(w8_leave18(token,app->msi147.job))notice(app,"Stage cleanup failed (1117). Retry before closing.");
 int x=w->bounds.x+24,y=w->bounds.y+62,width=w->bounds.width-48;const w8_info*info=w8_current();
 if(app->calc_error==1){
  text(x,y,"Software licenses",2,ink());
  app->source_crc=page74(x,y+50,(unsigned)width,(unsigned)(w->bounds.height-190)/24,windows8_licenses,app->offset);
  button(token,x,w->bounds.y+w->bounds.height-57,140,"Previous",OUTPUT_PREV8,0);
  button(token,x+154,w->bounds.y+w->bounds.height-57,140,"Read more",OUTPUT_NEXT8,0);
  button(token,x+308,w->bounds.y+w->bounds.height-57,140,"Back to app",BACK8,1);return;
 }
 if(app->calc_error==4){
  text(x,y,app->msi147.profile&W8_PROFILE_SETUP1412?"Run setup for an app":"Install as dependency",2,ink());
  ui73_fit(x,y+47,width,"Choose the installed app that needs this installer.",1,ink());
  char root[256];win_tx_header147 header;
  unsigned i=0;
  for(;i<8&&installed_owner1412(app->offset+i,root,&header);++i)
   button(token,x,y+92+(int)i*40,width,header.product,PRODUCT_ROW147+i,0);
  if(!i)text(x,y+96,"No installed apps are available.",1,ink());
  int bottom=w->bounds.y+w->bounds.height-57;
  button(token,x,bottom,140,"Back",BACK8,0);
  if(installed_owner1412(app->offset+8,root,&header))
   button(token,x+154,bottom,140,"More apps",PRODUCT_MORE147,0);
  return;
 }
 if(app->calc_error==3){
  text(x,y,"Installed dependencies",2,ink());
  ui73_fit(x,y+47,width,app->msi147.product,1,ink());
  unsigned count=0;char root[256];win_tx_header147 header;
  for(unsigned i=0;i<8;++i){
   unsigned type=dependency_row147(selected_root147(app),app->offset+i,root,&header);
   if(!type)break;
   char label[96];
   if(type==2){
    copy(label,"Repair saved EXE (",sizeof(label));
    unsigned at=length(label);
    memcpy(label+at,root+length(root)-32,8);label[at+8]=0;
    append(label,")",sizeof(label));
   }
   int row=y+92+(int)i*40;
   button(token,x,row,type==2?width-174:width,type==2?label:header.product,PRODUCT_ROW147+i,0);
   if(type==2)button(token,x+width-160,row,160,"Update EXE",UPDATE_SETUP_ROW1412+i,0);
   ++count;
  }
  if(!count)text(x,y+102,"No registered dependency was found for this app.",1,ink());
  button(token,x,w->bounds.y+w->bounds.height-57,140,"Back",BACK8,0);
  if(dependency_row147(selected_root147(app),app->offset+8,root,&header))
   button(token,x+154,w->bounds.y+w->bounds.height-57,170,"More dependencies",PRODUCT_MORE147,0);
  return;
 }
 if(app->calc_error==2){text(x,y,"Installed apps and recovery",2,ink());ui73_paragraph(x,y+45,width,2,"Choose an application to manage it. Its original download is not needed for removal.",ink());exe_record148 er;unsigned has_exe=exe_front_record148(&er)&&er.state!=EXE148_REMOVED;if(has_exe)button(token,x,y+110,width,er.state==EXE148_INSTALLED?"SumatraPDF 3.6.1 - original EXE":"SumatraPDF - interrupted EXE; inspect details",12300,0);unsigned count=has_exe;for(unsigned i=0;i<8;++i){char root[256];win_tx_header147 h;if(!inventory_product147(app->offset+i,root,&h))break;button(token,x,y+110+(int)(i+has_exe)*40,width,h.product,PRODUCT_ROW147+i,0);++count;}if(!count)text(x,y+120,"No registered applications or recovery records were found.",1,ink());button(token,x,w->bounds.y+w->bounds.height-57,140,"Back",BACK8,0);char root[256];win_tx_header147 h;if(inventory_product147(app->offset+8,root,&h))button(token,x+154,w->bounds.y+w->bounds.height-57,140,"More apps",PRODUCT_MORE147,0);return;}
 review_capture147(app,info);if(app->msi147.selected==1&&app->msi147.ready&&!review_source147(app)){if(product_state147(app,0)||product_state147(app,1)){app->msi147.selected=2;app->number=0;}else{app->msi147.ready=0;app->number=0;notice(app,"The installer changed. Review it again before installing.");}}
 unsigned selecting_dependency=dependency_review1412(app);
 unsigned component=!win_product_root147(selected_root147(app));
 unsigned legacy=app->msi147.ready&&(app->msi147.profile&W8_PROFILE_LEGACY147);unsigned pending_framework=app->msi147.ready&&w8_pending_framework_app1412(selected_root147(app));
 unsigned resume_framework=pending_framework&&app->msi147.selected==1&&app->msi147.ready&&w8_has_framework_review1412(app->msi147.job);
 unsigned installed=product_state147(app,0)&&!resume_framework,completion=product_state147(app,1),recovering=!(selecting_dependency&&app->msi147.selected==1)&&app->msi147.ready&&!installed&&!resume_framework&&!(app->msi147.selected==1&&!app->msi147.ready)&&(entry(selected_root147(app))||completion);
 if(installed&&legacy){
  win_tx_header147 current;
  legacy=product_header147(PRODUCT_ROOT8,&current,0)&&archive_examples147(PRODUCT_ROOT8,current.source_sha);
 }
 if(selecting_dependency)installed=legacy=recovering=completion=0;
 ui73_round(x,y,64,64,12,preferences.accent);text(x+13,y+18,legacy?"7z":!ui12_file_natural(ui12_file_extension(file_basename11(app->path)),"exe")?"EXE":"MSI",2,0x102d29);
 ui73_fit(x+84,y+4,width-250,app->msi147.ready?app->msi147.product:"Windows installer",2,ink());
 char identity[160];identity[0]=0;if(app->msi147.ready){copy(identity,app->msi147.version,sizeof(identity));append(identity,"  /  ",sizeof(identity));append(identity,app->msi147.publisher,sizeof(identity));}ui73_fit(x+84,y+38,width-100,app->msi147.ready?identity:"Choose an installer or double-click an MSI in Files.",1,ink());
 ui73_fit(x+width-150,y+9,150,info->state==1?"Working...":pending_framework?"Needs frameworks":installed?"Installed":recovering?"Recovery needed":"Not installed",1,ink());
 if(!w8_parallel_apps()||!info->job_id147)ui73_paragraph(x,y+84,width-190,2,"Native Windows application support is being expanded. Review shows package metadata without running custom actions.",ink());
 if(app->number==5){
  text(x,y+145,"Apply patch file replacements?",2,ink());
  ui73_paragraph(x,y+194,width,4,"Engacer OS will recheck the selected patch and replace its verified files for this application.",ink());
  ui73_fit(x,y+282,width,app->path,1,ink());
  button(token,x,y+340,150,"Go back",BACK8,0);
  button(token,x+166,y+340,190,"Apply replacements",CONFIRM8,1);
  return;
 }
 if(app->number){
  unsigned setup=app->msi147.profile&W8_PROFILE_SETUP1412;
  text(x,y+145,setup?(app->maintenance_target1412.setup_id[0]?"Update this EXE dependency?":selecting_dependency?"Run the reviewed setup?":"Install this EXE as a new app?"):app->number==1?(selecting_dependency?"Install this dependency?":"Install as a separate application?"):app->number==3?"Repair this application?":app->number==4?(component?"Update this dependency?":"Update this application?"):recovering?"Finish recovery?":component?"Remove this dependency?":"Remove this application?",2,ink());
  if(app->number==1&&selecting_dependency&&app->maintenance_target1412.requirement.error){
   char size[96],number[24];decimal(number,app->msi147.total_bytes);
   copy(size,"Payload in bytes: ",sizeof(size));append(size,number,sizeof(size));
   ui73_fit(x,y+194,width,app->path,1,ink());
   ui73_fit(x,y+220,width,size,1,ink());
   ui73_fit(x,y+248,width,"Install privately for this application only",1,ink());
  }else ui73_paragraph(x,y+194,width,5,setup?"The setup can read this app and write to its private temporary folder. MSI requests require separate confirmation.":app->number==1&&selecting_dependency?(app->msi147.profile&W8_PROFILE_FRAMEWORK1412?
   (w8_has_framework_review1412(app->msi147.job)?"The reviewed framework chain will install in the displayed order for the selected app.":"The reviewed framework will install inside the selected app."):
   "The reviewed MSI will install inside the selected app. Its registry effects are private to that app."):app->number==1?"" ENGINE_PRODUCT_NAME " will verify the reviewed source. An EXE opens its original setup window with access to its application folder, two approved shortcuts and a private temporary folder. MSI installation may run a bundled helper without system rights. Your documents stay separate.":app->number==3?"Engacer OS checks the original application files and replaces missing or damaged files using the saved installer. Application settings and personal documents are kept.":app->number==4?"Engacer OS checks this newer installer against the installed application before replacing the original files. The current installation is kept if the package changes its layout or registration.":recovering?"Engacer OS will finish the interrupted operation using its recovery records. Saved application files stay in Documents > Recovered applications. Your other files will not be removed.":"Unchanged application files and product registrations will be removed. Your documents and modified application files will be kept. You can install the application again later.",ink());
  if(app->number==1&&(app->msi147.profile&W8_PROFILE_APPX1412)&&w8_has_framework_review1412(app->msi147.job))
   ui73_fit(x,y+274,width,"The app becomes available after all reviewed frameworks are installed.",1,ink());
  if(app->number==1&&(app->msi147.profile&W8_PROFILE_EXE148)){ui73_fit(x,y+276,width,"Approved folder: " EXE148_ALIAS,1,ink());ui73_fit(x,y+300,width,"Original setup arguments: -install -d \"" EXE148_ALIAS "\"",1,ink());}
  if(selecting_dependency){
   win_tx_header147 owner;
   const char *root=app->maintenance_target1412.root;
   const char *label=product_header147(root,&owner,0)?owner.product:
                     equal(root,EXE148_ROOT)?"SumatraPDF":root+sizeof(WIN_PRODUCT_BASE147)-1;
   ui73_fit(x,y+274,width,label,1,ink());
   const w8_dependency_request1412 *request=&app->maintenance_target1412.requirement;
   if(request->error){
    char required[192];copy(required,"Required: ",sizeof(required));
    append_dependency1412(required,sizeof(required),request);
    ui73_fit(x,y+302,width,required,1,ink());
   }
  }
  button(token,x,y+340,150,"Go back",BACK8,0);button(token,x+166,y+340,190,setup?"Run setup":app->number==1?(selecting_dependency?"Install dependency":"Install app"):app->number==3?"Repair app":app->number==4?(component?"Update dependency":"Update app"):recovering?"Finish recovery":component?"Remove dependency":"Remove app",CONFIRM8,1);
  if(app->calc_error!=5)button(token,x+372,y+340,150,"Licenses",LICENSE8,0);return;
 }
 if(!installed){
  ui73_round(x,y+132,width,76,8,desktop_dark16()?0x142b35:0xe8f0f4);
  button(token,x+width-188,y+145,174,"Choose installer...",CHOOSE_MSI147,0);text(x+14,y+145,"Installer file",1,ink());ui73_fit(x+14,y+177,width-220,app->path,1,ink());
 }
 int actions=y+(installed?140:226);
 if(w8_pending()){
  if(info->state==1)button(token,x,actions,150,"Cancel task",CANCEL8,0);
  if(w8_parallel_apps()&&installed&&!component&&app->msi147.ready)
   button(token,x+502,actions,220,"Open app executable",RUN_PRODUCT1410,1);
 }else{
  if(recovering&&(app->msi147.profile&W8_PROFILE_EXE148)){
   exe_record148 record;
   if(exe_front_record148(&record)&&record.install_generation&&
      (record.state==EXE148_REMOVING||record.state==EXE148_INSTALL_VERIFIED1412))
    button(token,x,actions,166,record.state==EXE148_REMOVING?"Finish removal":"Finish installation",EXE_FINISH_REMOVE1412,1);
   else ui73_fit(x,actions+10,160,"Inspection required",1,ink());
  }else if(installed||(legacy&&(!app->msi147.selected||app->msi147.selected==1))||recovering||(app->msi147.selected==1&&app->msi147.ready&&(app->msi147.profile&(W8_PROFILE_GENERIC147|W8_PROFILE_EXE148|W8_PROFILE_APPX1412|(!selecting_dependency?W8_PROFILE_SETUP1412:W8_PROFILE_FRAMEWORK1412)))))button(token,x,actions,160,installed?(legacy?"Run 7-Zip console":component?"Remove dependency":"Remove app"):recovering?"Recover app":selecting_dependency?"Install dependency":"Install app",installed?(legacy?INFO8:REMOVE8):recovering?REMOVE8:INSTALL8,1);else if(app->msi147.selected){
   unsigned state=w8_stage_state18(app->msi147.job,app->path);
   if(state)button(token,x,actions,160,state==2?"Remove stage":"Stage only",state==2?DROP18:STAGE18,1);
   else ui73_fit(x,actions+10,160,"Review only",1,ink());
  }
  if(app->msi147.selected)button(token,x+174,actions,170,installed?(legacy?"Remove app":"Choose installer..."):"Review installer",installed?(legacy?REMOVE8:CHOOSE_MSI147):PREVIEW8,!legacy);
  button(token,x+358,actions,130,"Licenses",LICENSE8,0);button(token,x+736,actions,140,app->entered?"Hide details":"Details",DETAILS_MSI147,0);
  if(!installed&&app->msi147.selected&&!w8_pending()&&w8_stage_state18(app->msi147.job,app->path)==2&&!w8_stage_blocked36(app->msi147.job,app->path))
   button(token,x+502,actions,220,"Run staged installer",EXECUTE36,1);
  else if(installed&&!legacy&&!component&&app->msi147.ready)button(token,x+502,actions,220,"Open app executable",RUN_PRODUCT1410,1);
  else if(installed||(!entry(selected_root147(app))&&!completion))button(token,x+502,actions,220,"Check a Windows file",INSPECT141,0);
 }
 if(installed&&!legacy&&app->msi147.ready&&!w8_pending())
  button(token,x,y+194,220,"Check a Windows file",INSPECT141,0);
 if(installed&&legacy&&!w8_pending()){
  button(token,x,y+194,195,"7-Zip: test ZIP",ZIP8,0);button(token,x+209,y+194,195,"7-Zip: extract test",EXTRACT8,0);
  button(token,x+418,y+194,210,"7-Zip: file manager",GUI144,0);button(token,x+642,y+194,190,"Choose installer...",CHOOSE_MSI147,0);
  if(app->msi147.ready)button(token,x+174,y+246,220,"Open app executable",RUN_PRODUCT1410,0);
  else ui73_fit(x+174,y+255,width-174,"The test uses a separate sample document in your Documents folder.",1,ink());
 }
 if(installed&&!w8_pending()&&!(app->msi147.profile&W8_PROFILE_EXE148)){
  char cached[256];repair_source1412(cached,selected_root147(app));
  if(entry(cached))button(token,x,y+246,190,component?"Repair dependency":"Repair app",REPAIR_PRODUCT1410,0);
 }
 if(!w8_pending()&&installed&&!component&&app->msi147.selected==2){
  char bootstrap_record[256];
  copy(bootstrap_record,selected_root147(app),sizeof(bootstrap_record));
  append(bootstrap_record,W8_BOOTSTRAP_RECORD1412,sizeof(bootstrap_record));
  if(entry(bootstrap_record))button(token,x+625,y+246,190,"Review setup MSI",REVIEW_BOOTSTRAP1412,0);
  w8_dependency_request1412 request;
  unsigned assistance=saved_dependency1412(app,&request)&&(request.machine==0x8664||request.machine==0x014c);
  button(token,x+400,y+246,190,assistance?"Resolve dependency":"Add dependency",
         assistance?RESOLVE_DEPENDENCY1412:ADD_DEPENDENCY1412,0);
  if(assistance)button(token,x+400,y+202,190,"Download MSI",DOWNLOAD_DEPENDENCY1412,0);
  char root[256];win_tx_header147 header;
  if(dependency_row147(selected_root147(app),0,root,&header))
   button(token,x+600,y+246,180,"Dependencies",VIEW_DEPENDENCIES1412,0);
 }
 if(!selecting_dependency&&patch_ready1412(app))
  button(token,x+174,y+246,220,"Apply verified patch...",APPLY_MSP1412,1);
 else if(!selecting_dependency&&!w8_pending()&&update_ready1410(app))button(token,x+174,y+246,190,component?"Update dependency":"Update app",UPDATE_PRODUCT1410,1);
 if(w8_parallel_apps()&&info->job_id147){
  char label[48]="Next task    PID ",id[24];decimal(id,info->job_id147);append(label,id,sizeof(label));
  button(token,x,y+82,260,label,NEXT_TASK142,0);
 }
 if(!w8_pending()||w8_parallel_apps())button(token,x+width-174,y+82,174,"Installed apps",PRODUCTS147,0);
 if(!w8_pending()&&advanced_install1412(app))
  button(token,x+width-174,y+246,174,app->msi147.profile&W8_PROFILE_SETUP1412?"Choose target app":"Advanced options",ADVANCED_INSTALL1412,0);
 const char *root=selected_root147(app);
 unsigned dependency_failed=info->command==W8_RUN&&info->state==3&&info->dependency1412.error;
 w8_dependency_request1412 current13;
 unsigned dependency_selected=dependency_failed&&win_product_root147(root)&&
                              saved_dependency1412(app,&current13)&&
                              equal(root+sizeof(WIN_PRODUCT_BASE147)-1,info->dependency_app1412);
 char exit_message26[72]="Program exited with code ";
 if(info->state==3&&info->command==W8_RUN){
  char code[32];decimal(code,info->status);
  append(exit_message26,code,sizeof(exit_message26));
  append(exit_message26,".",sizeof(exit_message26));
 }
 const char*message=app->notice[0]?app->notice:
  info->message[0]&&(!dependency_failed||dependency_selected)?info->message:
  info->state==3&&info->command==W8_RUN&&!dependency_failed?exit_message26:
  info->state==1?"A Windows task is running...":info->state==2&&info->command==W8_RUN?"Finished successfully.":installed?(legacy?"Ready. Run the 7-Zip console or try creating and extracting a test archive.":"Installed. Choose an executable in the app folder to open it."):recovering?(app->msi147.profile&W8_PROFILE_EXE148?"An EXE operation was interrupted. Keep its files and protected record for inspection. Automatic EXE recovery is not supported yet.":"A previous operation needs recovery. Choose Recover app to finish it. The original download is not needed."):"Review checks the selected package. Installation requires your confirmation.";
 char dependency[240];
 if(!app->notice[0]&&dependency_selected){
  const w8_dependency_request1412 *request=&current13;
  const char *owner=info->dependency_app1412;
  if(app->msi147.ready&&app->msi147.product[0])owner=app->msi147.product;
  copy(dependency,owner,sizeof(dependency));
  append(dependency," requires ",sizeof(dependency));
  append_dependency1412(dependency,sizeof(dependency),request);
  message=dependency;
 }
 ui73_paragraph(x,y+294,width,info->command==W8_RUN||info->command==W8_INSPECT?2:3,message,ink());
 if(info->state==1&&info->command!=W8_RUN){
  unsigned filled=(unsigned)width*info->percent/100;ui73_round(x,y+374,width,8,4,desktop_dark16()?0x233c47:0xdce8ee);
  if(filled)ui73_round(x,y+374,(int)filled,8,4,preferences.accent);
  char progress[40];decimal(progress,info->percent);append(progress,"% complete",40);text(x,y+390,progress,1,ink());
 }
 if(app->msi147.ready&&info->state!=1&&info->command!=W8_RUN&&info->command!=W8_INSPECT){char summary[128],number[32];decimal(number,app->msi147.files);copy(summary,number,sizeof(summary));
  /* Installed records carry the file count, not the reviewed payload size. */
  append(summary,app->msi147.selected==2?" registered files":" files",sizeof(summary));
  if(app->msi147.selected!=2){
   append(summary,"  /  ",sizeof(summary));decimal(number,(app->msi147.total_bytes+1023)/1024);
   append(summary,number,sizeof(summary));append(summary," KiB payload",sizeof(summary));
  }
  ui73_fit(x,y+374,width,summary,1,ink());}
 if((!dependency_failed||dependency_selected)&&w->bounds.height>600&&info->output[0]&&
    (app->entered||info->command==W8_RUN||info->command==W8_INSPECT)){
  int top=y+(info->command==W8_RUN||info->command==W8_INSPECT?382:442);unsigned rows=(unsigned)(w->bounds.y+w->bounds.height-80-top)/24;
  text(x,top-28,app->maintenance_target1412.bootstrap&&info->command==W8_PREVIEW?"Setup MSI options and installer details":info->command==W8_INSPECT?"File check details - application not started":info->command==W8_RUN?"Output from the original Windows program":"Installer details",1,ink());
  app->source_crc=page74(x,top,(unsigned)width,rows,info->output,app->offset);
  button(token,x,w->bounds.y+w->bounds.height-57,140,"Previous",OUTPUT_PREV8,0);button(token,x+154,w->bounds.y+w->bounds.height-57,140,"More output",OUTPUT_NEXT8,0);
 }
}
static void sample_name8(char*out,const char*base,unsigned number,const char*extension){
 copy(out,base,256);if(number){char suffix[24];decimal(suffix,number+1);append(out,"-",256);append(out,suffix,256);}append(out,extension,256);
}
static unsigned run_archive_shortcut147(desktop_window*w,application*app,unsigned command){
 win_tx_header147 header;
 if(!app->msi147.ready||!(app->msi147.profile&W8_PROFILE_LEGACY147)||
    !equal(selected_root147(app),PRODUCT_ROOT8)||!installed8()||
    !product_header147(PRODUCT_ROOT8,&header,1)||!archive_examples147(PRODUCT_ROOT8,header.source_sha))
  return V6_INVALID;
 const char *source="",*arguments="";char sample_arguments[512],user[256];
 root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
 if(command==GUI144){source=PRODUCT_ROOT8 "/7zFM.exe";arguments="";}
 if(command==INFO8||command==ZIP8||command==EXTRACT8){source=PRODUCT_ROOT8 "/7z.exe";arguments=command==INFO8?"i":command==ZIP8?"a -tzip -mx=1 -mmt=off -y EngineOS-Windows.zip EngineOS-Windows.txt":"x -mmt=off -y -oEngineOS-Windows-Extracted EngineOS-Windows.zip";}
 if(command==ZIP8||command==EXTRACT8){
  char path[256],name[256],archive[256];unsigned chosen=100,latest=100;
  for(unsigned i=0;i<100;++i){sample_name8(name,"EngineOS-Windows",i,".zip");root_path(path,"Documents/");append(path,name,256);if(entry(path))latest=i;}chosen=latest==100?0:latest+1;
  if(command==ZIP8){
   if(chosen==100){notice(app,"The sample archive limit was reached. Move or remove old sample archives in Documents, then try again.");invalidate(w->bounds);return V6_INVALID;}
   sample_name8(archive,"EngineOS-Windows",chosen,".zip");copy(sample_arguments,"a -tzip -mx=1 -mmt=off -y ",512);append(sample_arguments,archive,512);append(sample_arguments," EngineOS-Windows.txt",512);
  }else{
   if(latest==100){notice(app,"Create a test archive first, then choose Extract test archive.");invalidate(w->bounds);return V6_INVALID;}
   sample_name8(archive,"EngineOS-Windows",latest,".zip");chosen=100;
   for(unsigned i=0;i<100;++i){sample_name8(name,"EngineOS-Windows-Extracted",i,"");root_path(path,"Documents/");append(path,name,256);if(!entry(path)){chosen=i;break;}}
   if(chosen==100){notice(app,"The sample folder limit was reached. Move or remove old extraction folders in Documents, then try again.");invalidate(w->bounds);return V6_INVALID;}
   sample_name8(name,"EngineOS-Windows-Extracted",chosen,"");copy(sample_arguments,"x -mmt=off -y -o",512);append(sample_arguments,name,512);append(sample_arguments," ",512);append(sample_arguments,archive,512);
  }arguments=sample_arguments;
 }
  if(command==ZIP8){char path[256];root_path(path,"Documents/EngineOS-Windows.txt");if(!entry(path)){static const char sample[]="Created in " ENGINE_PRODUCT_NAME " and archived by the original Windows 7-Zip application.\n";if(v6_put(m6_volume(),path,sizeof(sample)-1,memory_source,(void*)sample)){notice(app,"The sample document could not be created.");invalidate(w->bounds);return V6_INVALID;}}}
 return w8_start_app_args147(source,PRODUCT_ROOT8,user,header.alias,arguments);
}
static unsigned action_windows8(desktop_window*w,application*app,uint64_t token,unsigned command){
 (void)token;if(w->app!=WINDOWS8||command<PREVIEW8||(command>EXECUTE36&&command!=GUI144&&command!=NEXT_TASK142&&command!=12300&&command!=RUN_PRODUCT1410&&command!=REPAIR_PRODUCT1410&&command!=UPDATE_PRODUCT1410&&command!=ADD_DEPENDENCY1412&&command!=VIEW_DEPENDENCIES1412&&command!=ADVANCED_INSTALL1412&&command!=CONTEXT_DEPENDENCY1412&&command!=RESOLVE_DEPENDENCY1412&&command!=DOWNLOAD_DEPENDENCY1412&&command!=EXE_FINISH_REMOVE1412&&command!=APPLY_MSP1412&&command!=REVIEW_BOOTSTRAP1412&&(command<PRODUCT_ROW147||command>PRODUCT_MORE147)&&(command<UPDATE_SETUP_ROW1412||command>=UPDATE_SETUP_ROW1412+8)))return 0;
 if(command==STAGE18||command==DROP18||command==EXECUTE36){
  char user[256];root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
  unsigned job=app->msi147.job;
  unsigned state=w8_stage_state18(job,app->path);
  unsigned status=V6_INVALID;
  if(command==EXECUTE36){
   if(state==2&&!w8_pending()&&review_source147(app))status=w8_execute36(job,app->path,user);
   if(!status){app->msi147.ready=0;app->offset=0;}
   notice(app,status==V6_IO?"Storage error 1117. Installation did not start.":
              status==V6_FULL?"Insufficient space to start installation.":
              status==V6_NOTFOUND?"Installer changed. Review again.":
              status?"Cannot start this installer. Check format and review again.":"");
   invalidate(w->bounds);return 1;
  }
  if(command==DROP18&&state==2)status=w8_drop18(job);
  if(command==STAGE18&&state==1){
   if(review_source147(app))status=w8_stage18(job,app->path,user);
   else w8_drop18(job);
  }
  notice(app,status==V6_FULL?"Insufficient space for temporary storage.":status==V6_IO?"Storage error 1117. Check the stage before retrying.":status?
   "Permission expired or source changed. Review again.":command==DROP18?
   "Temporary helper removed.":w8_stage_blocked36(job,app->path)?
   "Copy verified. This helper needs writable executable code and cannot run natively.":"Temporary helper verified. Nothing executed or installed.");
  invalidate(w->bounds);return 1;
 }
 if(command==12300){memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));if(!exe_front_select148(app))notice(app,"This EXE record needs inspection. No operation started.");invalidate(w->bounds);return 1;}
 if(command==DETAILS_MSI147){app->entered^=1;invalidate(w->bounds);return 1;}
 if(command==LICENSE8){app->calc_error=1;app->offset=0;invalidate(w->bounds);return 1;}
 if(command==PRODUCTS147){app->calc_error=2;app->offset=0;invalidate(w->bounds);return 1;}
 if(command==ADVANCED_INSTALL1412){
  if(!w8_pending()&&advanced_install1412(app)){app->calc_error=4;app->offset=0;}
  invalidate(w->bounds);return 1;
 }
 if(app->calc_error==4&&command>=PRODUCT_ROW147&&command<PRODUCTS147){
  char root[256],user[256];win_tx_header147 header;
  root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
  if(!w8_pending()&&advanced_install1412(app)&&
     installed_owner1412(app->offset+command-PRODUCT_ROW147,root,&header)&&
     !w8_capture_install_target1412(W8_INSTALL,root,user,&app->maintenance_target1412)){
   app->calc_error=5;app->number=1;app->notice[0]=0;
  }else{
   app->calc_error=0;notice(app,"Review the installer and choose an available app.");
  }
  invalidate(w->bounds);return 1;
 }
 if(command>=UPDATE_SETUP_ROW1412&&command<UPDATE_SETUP_ROW1412+8){
  if(app->calc_error==3){
   char stage[256],user[256];win_tx_header147 header;
   const char *root=selected_root147(app);
   root_path(user,"");unsigned size=length(user);
   if(size&&user[size-1]=='/')user[size-1]=0;
   if(dependency_row147(root,app->offset+command-UPDATE_SETUP_ROW1412,stage,&header)==2&&
      !w8_capture_setup_update1412(stage,root,user,&app->maintenance_target1412))
    picker_begin12(token,P12_WINDOWS_MSI147);
   else notice(app,"This EXE installation changed. Open Dependencies again.");
  }
  invalidate(w->bounds);return 1;
 }
 if(app->calc_error==3&&command>=PRODUCT_ROW147&&command<PRODUCTS147){
  char path[256];win_tx_header147 header;
  const char *root=selected_root147(app);
  if(dependency_row147(root,app->offset+command-PRODUCT_ROW147,path,&header)==2){
   char user[256];root_path(user,"");unsigned size=length(user);
   if(size&&user[size-1]=='/')user[size-1]=0;
   unsigned status=w8_repair_published_setup1412(path,root,user);
   if(status)notice(app,"The saved EXE could not start.");
   else{app->calc_error=0;app->offset=0;notice(app,"Starting the saved setup for this app.");}
   invalidate(w->bounds);return 1;
  }
 }
 if(command>=PRODUCT_ROW147&&command<PRODUCTS147){memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));if(!select_product147(app,app->offset+command-PRODUCT_ROW147))notice(app,"This application record needs inspection; no task was started.");invalidate(w->bounds);return 1;}
 if(command==PRODUCT_MORE147){app->offset+=8;invalidate(w->bounds);return 1;}
 if(command==BACK8){cancel_assistance13(app);if(app->calc_error==5)memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));app->number=0;app->calc_error=0;app->offset=0;invalidate(w->bounds);return 1;}
 if(command==OUTPUT_PREV8){app->offset=0;invalidate(w->bounds);return 1;}
 if(command==OUTPUT_NEXT8){const char*source=app->calc_error==1?windows8_licenses:w8_current()->output;if(source[app->source_crc])app->offset=app->source_crc;invalidate(w->bounds);return 1;}
 if(command==NEXT_TASK142){w8_next_task();app->offset=0;app->notice[0]=0;invalidate(w->bounds);return 1;}
 if(command==CANCEL8){w8_cancel_task();app->notice[0]=0;invalidate(w->bounds);return 1;}
 if(w8_pending()&&!(command==RUN_PRODUCT1410&&w8_parallel_apps())){notice(app,"A Windows task is already running. Wait or cancel it.");invalidate(w->bounds);return 1;}
 if(command==EXE_FINISH_REMOVE1412){
  if(app->msi147.selected==2&&(app->msi147.profile&W8_PROFILE_EXE148)){
   char user[256];root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
   unsigned status=w8_exe_finish_recovery1412(user);
   notice(app,status?"Recovery is incomplete. The remaining files and record were kept.":
                     "The verified operation was completed.");
  }
  invalidate(w->bounds);return 1;
 }
 if(command==CHOOSE_MSI147){
  if(!component_update1412(app)){
   if(app->msi147.selected==2&&!win_product_root147(selected_root147(app))&&product_state147(app,0)){
    confirm_maintenance1412(app,W8_UPDATE1410,0);
    if(!component_update1412(app)){invalidate(w->bounds);return 1;}
   }else memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));
  }
  picker_begin12(token,P12_WINDOWS_MSI147);return 1;
 }
 if(command==VIEW_DEPENDENCIES1412){
  if(product_state147(app,0)&&win_product_root147(selected_root147(app))){
   app->calc_error=3;app->offset=0;
  }
  invalidate(w->bounds);return 1;
 }
 if(command==CONTEXT_DEPENDENCY1412){
  if(context_dependency_window1412==token){
   context_dependency_window1412=0;
   const w8_install_target1412 *ticket=&context_dependency1412;
   w8_install_target1412 current;
   if(!w8_capture_install_target1412(W8_INSTALL,ticket->root,ticket->user,&current)&&
      current.generation==ticket->generation&&select_product_root147(app,ticket->root)){
    app->maintenance_target1412=current;
    picker_begin12(token,P12_WINDOWS_MSI147);
   }else notice(app,"The installation changed. Open the app menu again.");
  }
  invalidate(w->bounds);return 1;
 }
 if(command==DOWNLOAD_DEPENDENCY1412){
  w8_dependency_request1412 request;
  if(app->msi147.selected==2&&product_state147(app,0)&&
     saved_dependency1412(app,&request)&&(request.machine==0x8664||request.machine==0x014c)){
   if(dependency_download1412&&desktop_lookup(&model,dependency_download1412)){
    notice(app,"Finish or close the existing dependency download first.");
   }else{
    memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));
    confirm_maintenance1412(app,W8_INSTALL,0);
    if(dependency_review1412(app)){
     uint64_t destination=launch(DOWNLOADS,0);
     if(destination){
      dependency_download1412=destination;
      dependency_download_owner1412=token;
      dependency_download_ticket1412=app->maintenance_target1412;
      dependency_download_ticket1412.requirement=request;
      desktop_window *window=desktop_lookup(&model,destination);
      if(window)notice(&apps[window-model.windows],"Enter the publisher's HTTPS address for the requested MSI.");
     }
     memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));
    }
   }
  }
  invalidate(w->bounds);return 1;
 }
 if(command==REVIEW_BOOTSTRAP1412){
  if(app->msi147.selected==2&&product_state147(app,0)){
   char user[256],source[256];
   root_path(user,"");
   unsigned length_user=length(user);
   if(length_user&&user[length_user-1]=='/')user[length_user-1]=0;
   w8_install_target1412 ticket;
   if(w8_start_bootstrap_review1412(selected_root147(app),user,&ticket,source))
    notice(app,"The saved setup MSI is missing or changed.");
   else{
    const v6_entry *input=entry(source);
    if(!input){w8_cancel();notice(app,"The saved setup MSI is missing.");}
    else{
     win_review147 *review=&app->msi147;
     memset(review,0,sizeof(*review));
     review->selected=1;review->waiting=1;review->job=w8_current()->job_id147;
     review->source_size=input->size;review->source_first=input->first;review->source_crc=input->crc;
     app->maintenance_target1412=ticket;
     app->entered=1;app->offset=0;
     copy(app->path,source,sizeof(app->path));
     notice(app,"Reviewing the setup MSI for this installation.");
    }
   }
  }
  invalidate(w->bounds);return 1;
 }
 if(command==ADD_DEPENDENCY1412||command==RESOLVE_DEPENDENCY1412){
  if(app->msi147.selected==2&&product_state147(app,0)){
   w8_dependency_request1412 request={0};
   if(command==RESOLVE_DEPENDENCY1412&&(!saved_dependency1412(app,&request)||(request.machine!=0x8664&&request.machine!=0x014c))){
    notice(app,"The saved dependency request changed. Open the app again.");
    invalidate(w->bounds);return 1;
   }
   memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));
   confirm_maintenance1412(app,W8_INSTALL,0);
   if(dependency_review1412(app)){
    app->maintenance_target1412.requirement=request;
    picker_begin12(token,P12_WINDOWS_MSI147);
   }
  }
  invalidate(w->bounds);return 1;
 }
 if(command==INSTALL8&&app->msi147.selected&&(!app->msi147.ready||!review_source147(app)||!(app->msi147.profile&(W8_PROFILE_LEGACY147|W8_PROFILE_GENERIC147|W8_PROFILE_EXE148|W8_PROFILE_APPX1412|(dependency_review1412(app)?W8_PROFILE_FRAMEWORK1412:W8_PROFILE_SETUP1412))))){notice(app,app->msi147.ready?"This package requires installer features that are not supported yet.":"Review this installer before installing.");invalidate(w->bounds);return 1;}
 if(command==INSTALL8||command==REMOVE8){
  if(command==INSTALL8)app->number=1;
  else confirm_maintenance1412(app,W8_REMOVE,2);
  invalidate(w->bounds);return 1;
 }
 if(command==APPLY_MSP1412){
  if(patch_ready1412(app))app->number=5;
  invalidate(w->bounds);return 1;
 }
 if(command==CONFIRM8&&app->number==5){
  app->number=0;
  if(!patch_ready1412(app)||w8_start_patch_apply1412(app->path,&app->maintenance_target1412))
   notice(app,"The patch or installation changed. Choose it again to review.");
  else notice(app,"Applying the verified patch replacements.");
  invalidate(w->bounds);return 1;
 }
 if(command==UPDATE_PRODUCT1410){
  if(update_ready1410(app)){
   if(component_update1412(app)){
    memcpy(app->maintenance_target1412.source_digest,app->msi147.digest,32);
    app->number=4;
   }else confirm_maintenance1412(app,W8_UPDATE1410,4);
  }
  invalidate(w->bounds);return 1;
 }
 if(command==REPAIR_PRODUCT1410){
  if(product_state147(app,0)&&!(app->msi147.profile&W8_PROFILE_EXE148))confirm_maintenance1412(app,W8_REPAIR1410,3);
  invalidate(w->bounds);return 1;
 }
 if(command==INSPECT141){picker_begin12(token,P12_WINDOWS_INSPECT);return 1;}
 if(command==RUN_PRODUCT1410){
  if(w8_pending_framework_app1412(selected_root147(app)))notice(app,"Review the original MSIX again to finish installing its frameworks.");
  else if(app->msi147.ready&&product_state147(app,0))picker_begin12(token,P12_WINDOWS_RUN1410);
  return 1;
 }
 unsigned job=0;const char*source=app->path,*arguments="";
 if(command==CONFIRM8){job=app->number==1?W8_INSTALL:app->number==2?W8_REMOVE:app->number==3?W8_REPAIR1410:app->number==4?W8_UPDATE1410:0;app->number=0;}
 if(command==PREVIEW8)job=W8_PREVIEW;
 if(command==GUI144||command==INFO8||command==ZIP8||command==EXTRACT8)job=W8_RUN;
 if(job){
  char user[256];root_path(user,"");unsigned n=length(user);if(n&&user[n-1]=='/')user[n-1]=0;
  unsigned result;
  if(job==W8_PREVIEW){win_review147*r=&app->msi147;const v6_entry*e=entry(source);r->ready=r->waiting=0;
   if(!e||e->kind!=1){notice(app,"Choose an available installer file first.");invalidate(w->bounds);return 1;}
   r->source_size=e->size;r->source_first=e->first;r->source_crc=e->crc;
   if(app->maintenance_target1412.bootstrap){
    char request[256];
    result=w8_start_bootstrap_review1412(app->maintenance_target1412.root,user,&app->maintenance_target1412,request);
    if(!result&&!equal(request,source)){w8_cancel();result=V6_NOTFOUND;}
   }else{
    /* No product identity exists yet. Never borrow an installed app's root. */
    const char*review=WIN_PRODUCT_BASE147 "{00000000-0000-0000-0000-000000000000}";
    result=entry(review)?V6_EXISTS:w8_start(job,source,review,user,arguments);
   }
   if(!result){r->waiting=1;r->job=w8_current()->job_id147;if(!app->maintenance_target1412.bootstrap)w8_watch18(r->job,token);}
  }else if(job==W8_INSTALL&&app->msi147.selected){
   if(!app->msi147.ready||!review_source147(app)||!(app->msi147.profile&(W8_PROFILE_LEGACY147|W8_PROFILE_GENERIC147|W8_PROFILE_EXE148|W8_PROFILE_APPX1412|W8_PROFILE_SETUP1412|W8_PROFILE_FRAMEWORK1412))){notice(app,"The reviewed installer is unavailable or changed. Review it again.");invalidate(w->bounds);return 1;}
   if(app->msi147.profile&W8_PROFILE_SETUP1412)
    result=dependency_review1412(app)?
      w8_start_setup1412(source,app->msi147.digest,&app->maintenance_target1412):
      w8_start_standalone_setup1412(source,app->msi147.digest,user,file_basename11(source));
   else if(dependency_review1412(app)){
    if(app->maintenance_target1412.setup_id[0]){notice(app,"Choose a reviewed setup EXE for this update.");invalidate(w->bounds);return 1;}
    if((app->msi147.profile&W8_PROFILE_FRAMEWORK1412)&&!app->maintenance_target1412.requirement.error&&
       w8_has_framework_review1412(app->msi147.job))
     result=w8_start_framework_chain1412(app->msi147.job,source,app->msi147.code,app->msi147.digest,&app->maintenance_target1412);
    else{
    if(app->msi147.profile&(W8_PROFILE_EXE148|W8_PROFILE_APPX1412)){notice(app,"Choose a supported x64 MSI for this dependency.");invalidate(w->bounds);return 1;}
    result=app->maintenance_target1412.bootstrap?
       w8_start_bootstrap_install1412(app->msi147.code,app->msi147.digest,&app->maintenance_target1412):
       w8_start_component1412(source,app->msi147.code,user,app->msi147.digest,&app->maintenance_target1412);
    }
   }else if(app->msi147.profile&W8_PROFILE_FRAMEWORK1412)result=V6_INVALID;
   else if((app->msi147.profile&W8_PROFILE_APPX1412)&&w8_has_framework_review1412(app->msi147.job))
    result=w8_start_framework_app1412(app->msi147.job,source,app->msi147.code,user,app->msi147.digest);
   else result=w8_start_reviewed147(job,source,app->msi147.root,user,arguments,app->msi147.digest);
  }else if(job==W8_UPDATE1410){
   if(!update_ready1410(app)){notice(app,"Review the available newer installer again.");invalidate(w->bounds);return 1;}
   result=w8_start_maintenance1412(job,source,selected_root147(app),user,app->msi147.digest,&app->maintenance_target1412);
  }else if(job==W8_REPAIR1410){
   const char *root=selected_root147(app);char cached[256];
   repair_source1412(cached,root);
   result=w8_start_maintenance1412(job,cached,root,user,0,&app->maintenance_target1412);
  }else if(job==W8_REMOVE){
   if(app->msi147.profile&W8_PROFILE_EXE148)source=EXE148_ROOT "/SumatraPDF.exe";
   const uint8_t *reviewed=app->msi147.selected==1&&app->msi147.ready&&
       (app->msi147.profile&(W8_PROFILE_GENERIC147|W8_PROFILE_LEGACY147))?app->msi147.digest:0;
   result=w8_start_maintenance1412(job,source,selected_root147(app),user,reviewed,&app->maintenance_target1412);
  }else if(job==W8_RUN){
   notice(app,"");result=run_archive_shortcut147(w,app,command);
   if(result&&app->notice[0])return 1;
  }
  else result=V6_INVALID;
  if(job==W8_INSTALL&&dependency_review1412(app)&&result==V6_NOTFOUND){
   /* Do not leave a stale owner or a standalone retry of this review. */
   app->msi147.ready=0;app->msi147.waiting=0;app->calc_error=0;
   memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));
   notice(app,"The installation changed. Select the app and its dependency again.");
   invalidate(w->bounds);return 1;
  }
  if(app->calc_error==5){app->calc_error=0;memset(&app->maintenance_target1412,0,sizeof(app->maintenance_target1412));}
  unsigned maintenance=job==W8_REMOVE||job==W8_REPAIR1410||job==W8_UPDATE1410;
  notice(app,(maintenance||command==CONFIRM8)&&result==V6_NOTFOUND?"The installation changed. Select it again before continuing.":
             maintenance&&result==V6_BUSY?"Close the app and stop its background services, then try again.":
             job==W8_INSTALL&&result==V6_EXISTS?"This app already has files or a recovery record. Open Installed apps.":
             job==W8_INSTALL&&result==V6_FULL?"Free disk space for the reviewed packages before installing.":
             result?"The Windows task could not start. Open System Monitor for memory details.":"");
  app->offset=0;
 }invalidate(w->bounds);return 1;
}
