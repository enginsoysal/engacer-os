/* Text and common buttons for the native COMCTL32 v6 TaskDialog entry point. */
enum { TASK_DIALOG_TEXT1413=160 };

static unsigned task_dialog_text1413(HANDLE instance,const WCHAR *input,WCHAR *out)
{
 if(!input){out[0]=0;return 0;}
 if((uintptr_t)input<=UINT16_MAX){
  if(!instance)return 87;
  const WCHAR *resource=0;
  int units=f_LoadStringW(instance,(unsigned)(uintptr_t)input,(WCHAR*)&resource,0);
  if(!resource||units<0)return 1814;
  if(units>=TASK_DIALOG_TEXT1413)return 206;
  memcpy(out,resource,(size_t)units*sizeof(*out));
  out[units]=0;
  return 0;
 }
 for(unsigned i=0;i<TASK_DIALOG_TEXT1413;++i){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(input+i),sizeof(*input),1,0,0))return 87;
  out[i]=input[i];
  if(!out[i])return 0;
 }
 return 206;
}

static int task_dialog_error1413(unsigned error)
{
 return error?(int)(0x80070000u|(error&65535)):(int)0x80004005u;
}

static int MS f_TaskDialog(HANDLE owner,HANDLE instance,const WCHAR *title,
                           const WCHAR *instruction,const WCHAR *content,
                           unsigned buttons,const WCHAR *icon,int *selected)
{
 if(selected&&sys8(W8_SYS_ACCESS,(uintptr_t)selected,sizeof(*selected),2,0,0))
  return (int)0x80070057u;
 if(selected)*selected=0;
 if(buttons&~63u)return (int)0x80070057u;
 if(icon&&(uintptr_t)icon>UINT16_MAX)return (int)0x80070057u;
 if(icon&&(uintptr_t)icon>=UINT16_C(0xfffc))return (int)0x80004001u;
 if(icon&&!instance)return (int)0x80070057u;

 WCHAR window_title[TASK_DIALOG_TEXT1413],main_instruction[TASK_DIALOG_TEXT1413],
       body[TASK_DIALOG_TEXT1413],module[512];
 if(!title){
  unsigned units=f_GetModuleFileNameW(0,module,512);
  if(!units||units>=512)return task_dialog_error1413(f_GetLastError());
  title=module;
  for(unsigned i=0;i<units;++i)if(module[i]=='\\'||module[i]=='/')title=module+i+1;
 }
 unsigned status=task_dialog_text1413(instance,title,window_title);
 if(!status)status=task_dialog_text1413(instance,instruction,main_instruction);
 if(!status)status=task_dialog_text1413(instance,content,body);
 if(status)return task_dialog_error1413(status);

 static const unsigned ids[]={1,6,7,2,4,8};
 static const WCHAR *const labels[]={u"OK",u"Yes",u"No",u"Cancel",u"Retry",u"Close"};
 if(!buttons)buttons=1;
 unsigned count=0;
 for(unsigned i=0;i<6;++i)count+=(buttons>>i)&1u;
 dialog_template145 *parsed=calloc8(1,sizeof(*parsed));
 if(!parsed)return (int)0x8007000eu;
 parsed->style=0x80c80800;
 parsed->width=392;parsed->height=94;
 parsed->title.text=window_title;
 int text_x=icon?44:12;
 if(icon)parsed->items[parsed->count++]=(dialog_item145){
  .style=0x50000003,.id=100,.x=12,.y=12,.width=26,.height=26,
  .class_name={.ordinal=0x82},.title={.ordinal=(unsigned)(uintptr_t)icon}};
 if(main_instruction[0])parsed->items[parsed->count++]=(dialog_item145){
  .style=0x50000000,.id=101,.x=text_x,.y=12,.width=380-text_x,.height=20,
  .class_name={.ordinal=0x82},.title={.text=main_instruction}};
 if(body[0])parsed->items[parsed->count++]=(dialog_item145){
  .style=0x50000000,.id=102,.x=text_x,.y=main_instruction[0]?36:12,
  .width=380-text_x,.height=20,.class_name={.ordinal=0x82},.title={.text=body}};
 unsigned position=0;
 for(unsigned i=0;i<6;++i){
  if(!(buttons&(1u<<i)))continue;
  parsed->items[parsed->count++]=(dialog_item145){
   .style=0x50010000u|(position==0),.id=ids[i],
   .x=380-(int)(64*(count-position)),.y=70,.width=59,.height=14,
   .class_name={.ordinal=0x80},.title={.text=labels[i]}};
  ++position;
 }
 dialog_context145 *dialog=dialog_create145(instance,parsed,owner,message_box_proc1412,
                                           buttons&8?2:0,1);
 free8(parsed);
 if(!dialog)return task_dialog_error1413(f_GetLastError());
 int64_t result=dialog_loop145(dialog);
 if(result<=0)return (int)0x80004005u;
 if(selected){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)selected,sizeof(*selected),2,0,0))
   return (int)0x80070057u;
  *selected=(int)result;
 }
 return 0;
}
