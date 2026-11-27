/* Queue-only MsgWait uses the existing object-wait scheduler and lazy queue. */
static uint64_t ui_message_timer_deadline148(unsigned thread,unsigned mask){
 if(!(mask&16u))return UINT64_MAX;ui_timer_page144*page=ui_timer_pages144[active_space142];wui_queue144*q=ui_queue144(active_space142,thread,0);uint64_t due=UINT64_MAX;if(page&&q)for(unsigned i=0;i<64;++i){ui_timer_record144*t=page->items+i;if(t->period&&t->thread==thread&&t->due>q->timer_seen148&&t->due<due)due=t->due;}return due;
}
static unsigned ui_message_ready148(unsigned thread,unsigned mask,unsigned available){
 wui_queue144 *q=ui_queue144(active_space142,thread,0);
 if(!q)return 0;
 if(q->new_input148&mask)return 1;
 if(available){
  if(q->quit&&(mask&264u))return 1;
  for(unsigned i=0;i<q->count;++i){
   unsigned message=q->items[i].message;
   unsigned category=8u|256u;
   if(message>=0x100&&message<=0x109)category|=1;
   if(message==0x200)category|=2;
   if(message>=0x201&&message<=0x20e)category|=4;
   if(message==0x312)category|=128;
   if(category&mask)return 1;
  }
 }
 uint64_t due=ui_message_timer_deadline148(thread,mask);
 return due!=UINT64_MAX&&due<=m3_clock_ticks()*10;
}
