/* Process-private WNDCLASSW model. Atoms live until UnregisterClassW. */
typedef struct {
 unsigned style;proc36 proc;int cls_extra,win_extra;
 unsigned instance,icon,cursor,background;
 const u16 *menu,*name;
} definition36;
typedef struct class36 {
 definition36 def;
 u16 name[64];
 unsigned atom,windows;
} class36;
static class36 registered36[64];
static unsigned atom36=0;
_Static_assert(sizeof(definition36)==40,"i386 WNDCLASSW");
static unsigned fold36(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
static class36 *find_class36(const u16 *name){
 for(unsigned i=0;i<64;i++){
  class36 *c=registered36+i;if(!c->atom)continue;
  if((unsigned)name<=65535){if(c->atom==(unsigned)name)return c;continue;}
  unsigned j=0;
  while(fold36(c->name[j])==fold36(name[j])){
   if(!name[j])return c;
   j++;
  }
 }
 return 0;
}
static unsigned WINAPI register36(const definition36 *d){
 if(!d||!d->proc||(unsigned)d->name<=65535||!d->name[0]||d->cls_extra||
    d->win_extra<0||d->win_extra>4096)return fail(87);
 if(d->menu)return fail(50);
 if(match(d->name)||find_class36(d->name))return fail(1410);
 unsigned slot=0;while(slot<64&&registered36[slot].atom)slot++;
 if(slot==64||atom36==65535)return fail(1816);
 class36 *c=registered36+slot;
 unsigned n=0;
 for(;d->name[n];n++){if(n==63)return fail(122);c->name[n]=d->name[n];}
 c->name[n]=0;c->def=*d;c->def.name=c->name;
 c->atom=++atom36;return c->atom;
}
static int WINAPI unregister36(const u16 *name,unsigned instance){
 class36 *c=find_class36(name);if(!c||(instance&&instance!=c->def.instance))return fail(1411);
 if(c->windows)return fail(1412);
 c->atom=0;return 1;
}
static unsigned WINAPI class_value36(unsigned id,int index){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(!w->cls)return fail(50);
 definition36 *d=&w->cls->def;
 switch(index){
 case -12:return d->cursor;
 case -26:return d->style;
 case -16:return d->instance;
 case -24:return (unsigned)d->proc;
 case -32:return w->cls->atom;
 default:return fail(50);
 }
}
static unsigned WINAPI change_class36(unsigned id,int index,unsigned value){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(!w->cls||index!=-12)return fail(50);
 if(value&&((value&0xffff0000u)!=0x43000000u||!wui_stock_cursor36(value&65535)))return fail(6);
 unsigned old=w->cls->def.cursor;
 w->cls->def.cursor=value;return old;
}
