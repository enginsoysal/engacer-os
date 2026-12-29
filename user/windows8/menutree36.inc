/* Process-owned menu trees. References are opaque IDs so a separately
 * destroyed submenu cannot leave an address into released memory. */
typedef struct entry36 {
 struct entry36 *next;
 unsigned state,type,id,submenu;
 u16 text[];
} entry36;
typedef struct menu36 {
 struct menu36 *next;
 unsigned handle,count,parent;
 entry36 *first,*last;
} menu36;
static menu36 *menus36;
static unsigned menu_serial36;
static menu36 *find_menu36(unsigned handle){
 for(menu36 *m=menus36;m;m=m->next)if(m->handle==handle)return m;
 return 0;
}
static unsigned WINAPI popup36(void){
 if(menu_serial36==0xfffffff)return fail(1816);
 menu36 *m=bridge.allocate(0,sizeof(*m),0x3000,4);if(!m)return 0;
 *m=(menu36){.handle=0x50000000u+(++menu_serial36),.next=menus36};
 menus36=m;return m->handle;
}
static int WINAPI is_menu36(unsigned handle){return !!find_menu36(handle);}
static int WINAPI menu_count36(unsigned handle){
 menu36 *m=find_menu36(handle);if(m)return m->count;
 fail(1401);return -1;
}
static entry36 *menu_item36(menu36 *m,unsigned id,int position){
 if(!m)return 0;
 unsigned at=0;
 for(entry36 *i=m->first;i;i=i->next,at++){
  if(position?at==id:i->id==id)return i;
  if(!position&&i->submenu){
   entry36 *item=menu_item36(find_menu36(i->submenu),id,0);
   if(item)return item;
  }
 }
 return 0;
}
static unsigned WINAPI menu_id36(unsigned h,int index){
 entry36 *i=menu_item36(find_menu36(h),index,1);
 return i&&!i->submenu?i->id:UINT32_MAX;
}
static unsigned WINAPI menu_enable36(unsigned h,unsigned id,unsigned flags){
 entry36 *i=menu_item36(find_menu36(h),id,!!(flags&0x400));
 if(!i)return UINT32_MAX;
 unsigned previous=i->state&3;
 i->state=(i->state&~3u)|(flags&3);
 return previous;
}
static unsigned menu_height36(menu36 *m){
 unsigned depth=1;
 for(entry36 *i=m->first;i;i=i->next)if(i->submenu){
  menu36 *s=find_menu36(i->submenu);
  if(s){unsigned n=1+menu_height36(s);if(n>depth)depth=n;}
 }
 return depth;
}
static int WINAPI append36(unsigned h,unsigned flags,unsigned id,const u16 *text){
 menu36 *m=find_menu36(h);if(!m)return fail(1401);
 if(flags&~0x81bu)return fail(50);
 menu36 *sub=0;
 if(flags&0x10){
  sub=find_menu36(id);
  if(!sub||sub->parent||flags&0x800)return fail(87);
  unsigned depth=menu_height36(sub);
  for(menu36 *p=m;p;p=find_menu36(p->parent))
   if(p==sub||++depth>32)return fail(87);
 }
 unsigned length=0;
 if(text&&!(flags&0x800))while(text[length]){
  if(length==2047)return fail(206);
  length++;
 }
 entry36 *i=bridge.allocate(0,sizeof(*i)+2*(length+1),0x3000,4);if(!i)return 0;
 i->next=0;i->state=flags&11;i->type=flags&0x800;
 i->id=sub?0:id;i->submenu=sub?id:0;
 for(unsigned j=0;j<length;j++)i->text[j]=text[j];
 i->text[length]=0;
 if(sub)sub->parent=h;
 if(m->last)m->last->next=i;else m->first=i;
 m->last=i;m->count++;return 1;
}
static int WINAPI destroy_menu36(unsigned h){
 menu36 **link=&menus36;
 while(*link&&(*link)->handle!=h)link=&(*link)->next;
 if(!*link)return fail(1401);
 menu36 *m=*link;*link=m->next;
 int ok=1;
 for(entry36 *i=m->first,*next;i;i=next){
  next=i->next;
  if(i->submenu&&find_menu36(i->submenu)&&!destroy_menu36(i->submenu))ok=0;
  if(!bridge.release(i,0,0x8000))ok=0;
 }
 return bridge.release(m,0,0x8000)&&ok;
}

#include <engine/system-menu36.h>
static unsigned WINAPI system_menu36(unsigned id,int revert){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread!=bridge.tid())return fail(5);
 if(!(w->style&0x80000))return 0;
 if(revert){
  if(is_menu36(w->system_menu))destroy_menu36(w->system_menu);
  w->system_menu=0;return 0;
 }
 if(is_menu36(w->system_menu))return w->system_menu;
 unsigned h=popup36();if(!h)return 0;
 for(unsigned i=0;i<sizeof(system_items36)/sizeof(system_items36[0]);i++){
  if(!append36(h,system_flags36(i,w->style),system_items36[i].id,system_items36[i].text)){
   destroy_menu36(h);return 0;
  }
 }
 w->system_menu=h;return h;
}
