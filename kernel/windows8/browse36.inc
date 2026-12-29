/* Filesystem-only SHBrowseForFolderW. A caller without a window gets
 * a transient owner for the existing native common dialog. */
#include <engine/winpidl36.h>
static int64_t ui_syscall144(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,trap_frame*);
_Static_assert(sizeof(wui_description144)<=1024,"browse scratch");
static int64_t browse_finish36(picker_request146*r){
 unsigned error=r->error;
 folder_item36 item={0};
 unsigned bytes=0;
 if(!error&&!r->result[0])error=1223;
 if(!error){
  const v6_entry*dir=find8(r->result);
  if(!dir||dir->kind!=2||!picker_granted146(&r->view,r->result,0))error=3;
 }
 if(!error){
  uint16_t wide[512];
  unsigned n=0;
  error=picker_windows146(&r->view,r->result,wide,&n);
  if(!error&&n>=260)error=206;
  if(!error){
   memcpy(item.path,wide,(n+1)*2);
   bytes=folder_pack36(&item);
   if(!bytes)error=123;
  }
  if(!error&&r->ofn.file){
   unsigned start=n;
   while(start&&wide[start-1]!='\\')--start;
   if(user8(r->ofn.file,wide+start,(n-start+1)*2,1))error=998;
  }
  if(!error&&user8(r->ofn.reserved_pointer,&item,bytes,1))error=998;
 }
 uint64_t temporary=r->ofn.owner?0:r->view.owner;
 picker_free146();
 if(temporary)ui_destroy144(temporary);
 return error?-(int64_t)error:(int64_t)bytes;
}
static int64_t browse36(uint64_t address,uint64_t scratch,unsigned compat,trap_frame*f){
 picker_request146*r=picker_request;
 if(r){
  if(!r->view.folder||!picker_caller146(r->view.generation)||r->address!=address||
     r->ofn.reserved_pointer!=scratch)return -170;
  if(r->state==3)return browse_finish36(r);
 }else{
  uint64_t owner,display,title;
  unsigned flags;
  if(!address)return -87;
  if(compat){
   uint32_t b[8];
   if(user8(address,b,sizeof(b),0))return -998;
   if(b[1]||b[5])return -50;
   owner=b[0];display=b[2];title=b[3];flags=b[4];
  }else{
   uint64_t b[8];
   if(user8(address,b,sizeof(b),0))return -998;
   if(b[1]||b[5])return -50;
   owner=b[0];display=b[2];title=b[3];flags=(unsigned)b[4];
  }
  if(flags&~1u)return -50;
  if(!user_access142(scratch,1024,2))return -998;
  if(picker_generation146>=INT64_MAX)return -1816;
  r=ui_page144();if(!r)return -8;
  unsigned error=picker_string146(title,r->view.title,sizeof(r->view.title),0);
  if(error){ui_free144(r);return -(int64_t)error;}
  if(!r->view.title[0])memcpy(r->view.title,"Choose a folder",16);
  memcpy(r->view.user_root,input8.user_root,256);
  memcpy(r->view.product_root,input8.product_root,256);
  memcpy(r->view.directory,input8.user_root,256);
  r->view.folder=1;r->ofn.file=display;r->ofn.owner=owner;
  r->ofn.reserved_pointer=scratch;
  if(owner){
   ui_window144*w=ui_owned144(owner);
   if(!w||w->thread!=current142||!w->view.description.visible||w->view.description.parent){ui_free144(r);return -1400;}
   r->view.owner=owner;
  }else{
   wui_description144 d={.bounds={120,120,400,128},.style=0x10c80000,
      .visible=1,.enabled=1,.title=u"Choose a folder",.class_name=u"#32770"};
   if(user8(scratch,&d,sizeof(d),1)){ui_free144(r);return -998;}
   int64_t h=ui_syscall144(WUI_CREATE144,0,scratch,0,0,f);
   if(h<=0){ui_free144(r);return h?h:-8;}
   r->view.owner=h;
  }
  r->space=active_space142;r->thread=current142;r->address=address;
  r->view.generation=++picker_generation146;r->state=1;picker_request=r;
 }
 threads142[current142].deadline=UINT64_MAX;threads142[current142].state=T144_GUI;
 context8=*f;
 if(compat)context8.rip-=7;
 context8.rax=0;w8_active=0;w8_escape();
 return -995;
}
