#include <engine/crterror36.h>
static int pe32_modal36(trap_frame *frame,uint32_t scratch,const char *message){
 private_space142 *space=spaces142[active_space142];
 if(!space->crt_dialog36){
  wui_description144 d={.bounds={120,120,480,150},.style=0x10c80000,
                         .visible=1,.enabled=1,.title=u"Runtime Error",.class_name=u"#32770"};
  if(user8(scratch,&d,sizeof(d),1))return 0;
  int64_t h=ui_syscall144(WUI_CREATE144,0,scratch,0,0,frame);
  if(h<=0)return 0;
  space->crt_dialog36=h;
  ui_window144 *w=ui_owned144(h);
  wui_draw144 line={.kind=2,.color=0x192331,.bounds={20,16,430,16},.clip={0,0,460,118}};
  while(*message){
   while(*message=='\r'||*message=='\n')++message;
   if(!*message)break;
   unsigned n=0;
   while(*message&&*message!='\r'&&*message!='\n')line.text[n++]=*message++;
   line.text[n]=0;
   if(!w||ui_draw_store144(w,&line,0)<0){ui_destroy144(h);space->crt_dialog36=0;return 0;}
   line.bounds.y+=28;
  }
 }
 wui_filter144 filter={.window=space->crt_dialog36,.remove=1};
 if(user8(scratch,&filter,sizeof(filter),1))return 0;
 /* On wake restart the thunk, including its EAX load. The dialog remains
  * owned by this process until the close event or process teardown. */
 for(;;){
  wui_message144 m;
  int64_t r=ui_syscall144(WUI_PEEK144,0,scratch+64,scratch,0,frame);
  if(r<0)return 0;
  if(!r){
   trap_frame resume=*frame;
   resume.rip-=7;
   if(ui_syscall144(WUI_WAIT144,0,0,scratch,0,&resume)<0)return 0;
   continue;
  }
  if(user8(scratch+64,&m,sizeof(m),0))return 0;
  if(m.message==0x10||m.message==0x12||
     (m.message==0x100&&(m.wparam==13||m.wparam==27))){
   ui_destroy144(space->crt_dialog36);space->crt_dialog36=0;return 1;
  }
 }
}
static uint32_t pe32_amsg36(trap_frame *frame,unsigned error){
 private_space142 *space=spaces142[active_space142];
 char message[128];
 unsigned length=crt_message36(error,message);
 uint32_t scratch=(uint32_t)frame->rsp-1024;
 if(frame->rsp>=1024&&user_access142(scratch,1024,2)){
  if((space->crt_error_mode36==2||(!space->crt_error_mode36&&space->crt_type36==2))&&
     pe32_modal36(frame,scratch,message)){finish8(255);return 0;}
  uint32_t h=input8.startup_flags147&0x100?(uint32_t)input8.std_handles147[2]:(input8.startup_flags&W8_DETACHED_PROCESS36?0:3);
  uint32_t a[]={h,scratch,length,scratch+128,0};
  if(!user8(scratch,message,length,1)&&
     ((h>>30)==3?pe32_pipe28(frame,X86_WRITE1410,a):pe32_write1410(a))){
   finish8(255);return 0;
  }
 }
 output8(message,length);
 finish8(255);return 0;
}
