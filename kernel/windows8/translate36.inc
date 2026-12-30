/* Shared x86 / x64 translation of posted virtual keys. Desktop input
 * already supplies character events and must not be translated twice. */
static unsigned ui_character36(unsigned vk,const uint8_t *keys){
 if(vk>255)return 0;
 unsigned shift=!!(keys[16]&128),ctrl=!!(keys[17]&128);
 if(vk>='A'&&vk<='Z'){
  if(ctrl)return vk-'A'+1;
  return (shift^(keys[20]&1))?vk:vk+32;
 }
 if(ctrl){
  if(vk==0x0d)return 10;
  if(vk==8)return 127;
  if(vk==0xdb||vk==0xdc||vk==0xdd)return vk-0xdb+27;
  if(vk!=9&&vk!=27&&vk!=32)return 0;
 }
 if(shift&&vk>='0'&&vk<='9')return ")!@#$%^&*("[vk-'0'];
 unsigned c=keymap145(vk,2,0);
 if(!shift||!c)return c;
 const char *plain=";=,-./\x60[\\]'",*upper=":+<_>?\x7e{|}\"";
 for(unsigned i=0;plain[i];i++)if((unsigned)plain[i]==c)return upper[i];
 return c;
}
static int64_t ui_translate36(uint64_t handle,uint64_t pointer){
 wui_message144 m;
 if(user8(pointer,&m,sizeof(m),0))return -998;
 if(m.message!=0x100&&m.message!=0x101&&m.message!=0x104&&m.message!=0x105)return 0;
 if(handle){
  ui_window144 *w=ui_owned144(handle);
  if(!w)return -1400;
  if(w->thread!=current142)return -5;
 }
 if(m.message==0x101||m.message==0x105)return 1;
 wui_queue144 *q=ui_queue144(active_space142,current142,1);
 if(!q)return -8;
 const wui_message144 *last=&q->last_key36;
 /* Win32 MSG has no private field. Recognize the last retrieved native
    key on this thread by its stable fields, including window generation. */
 if(last->reserved[0]&&last->window==handle&&last->time==m.time&&
    last->message==m.message&&last->wparam==m.wparam&&last->lparam==m.lparam)return 1;
 unsigned ch=m.wparam<=255?ui_character36((unsigned)m.wparam,q->keys):0;
 if(!ch)return 1;
 wui_message144 out={.window=handle,.message=m.message+2,.wparam=ch,
                     .lparam=m.lparam,.time=(uint32_t)(m3_clock_ticks()*10),.x=m.x,.y=m.y};
 return ui_enqueue144(active_space142,current142,&out,0)?1:-1816;
}
