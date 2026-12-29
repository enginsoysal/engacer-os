/* Use the compositor's current description for every coordinate query.
 * In particular, a user drag can change the origin since creation. */
_Static_assert(sizeof(wui_view144)==840,"window query ABI");
static int read_window(unsigned id,wui_view144 *v){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(!bridge.call(WUI_QUERY144,w->native,v))return 0;
 wui_description144 *d=&v->description;
 w->width=wui_client_width36(d->bounds.width,d->style,!w->parent);
 w->height=wui_client_height36(d->bounds.height,d->style,!w->parent,v->menu_height);
 return 1;
}
static int update_window(unsigned id,wui_description144 *d){
 window36 *w=lookup(id);
 return w?bridge.call(WUI_UPDATE144,w->native,d):fail(1400);
}
static int WINAPI client_rect(unsigned id,int *out){
 wui_view144 v;
 if(!out)return fail(87);
 if(!read_window(id,&v))return 0;
 window36 *w=lookup(id);if(!w)return fail(1400);
 out[0]=out[1]=0;out[2]=w->width;out[3]=w->height;return 1;
}
static int WINAPI window_rect(unsigned id,int *out){
 wui_view144 v;
 if(!out)return fail(87);
 if(!read_window(id,&v))return 0;
 wui_rect144 r=v.description.bounds;
 for(window36 *w=lookup(id);w&&w->parent;){
  w=lookup(w->parent);if(!w||!read_window(w->id,&v))return fail(1400);
  int border=!!(v.description.style&0x00800000u);
  r.x+=v.description.bounds.x+(w->parent?border:1);
  r.y+=v.description.bounds.y+(w->parent?border:40+(int)v.menu_height);
 }
 out[0]=r.x;out[1]=r.y;out[2]=r.x+r.width;out[3]=r.y+r.height;return 1;
}
static int translate(unsigned id,int *point,int direction){
 wui_view144 v;
 if(!point)return fail(87);
 int r[4];if(!window_rect(id,r)||!read_window(id,&v))return 0;
 int border=!!(v.description.style&0x00800000u);
 int64_t x=(int64_t)point[0]+direction*(r[0]+(v.description.parent?border:1));
 int64_t y=(int64_t)point[1]+direction*(r[1]+(v.description.parent?border:40+(int)v.menu_height));
 if(x<INT32_MIN||x>INT32_MAX||y<INT32_MIN||y>INT32_MAX)return fail(87);
 point[0]=(int)x;point[1]=(int)y;return 1;
}
static int WINAPI to_screen(unsigned id,int *point){return translate(id,point,1);}
static int WINAPI to_client(unsigned id,int *point){return translate(id,point,-1);}
static int WINAPI is_window(unsigned id){wui_view144 v;return lookup(id)&&read_window(id,&v);}
static int WINAPI visible(unsigned id){
 wui_view144 v;
 do{
  if(!read_window(id,&v)||!v.description.visible)return 0;
  window36 *w=lookup(id);if(!w)return 0;
  id=w->parent;
 }while(id);
 return 1;
}
static int WINAPI enabled(unsigned id){wui_view144 v;return read_window(id,&v)&&v.description.enabled;}
static int WINAPI enable(unsigned id,int on){
 wui_view144 v;if(!read_window(id,&v))return 0;
 unsigned old=v.description.enabled;
 v.description.enabled=!!on;
 if(on)v.description.style&=~0x08000000u;else v.description.style|=0x08000000u;
 return update_window(id,&v.description)&&!old;
}
static int WINAPI set_text(unsigned id,const u16 *text){
 wui_view144 v;if(!read_window(id,&v))return 0;
 unsigned i=0;
 if(text)while(text[i]){
  if(i>=127)return fail(122);
  v.description.title[i]=text[i];i++;
 }
 for(;i<128;i++)v.description.title[i]=0;
 if(!update_window(id,&v.description))return 0;
 window36 *w=lookup(id);return w&&(w->kind==PROGRESS36||paint(w));
}
static int WINAPI get_text(unsigned id,u16 *text,int capacity){
 wui_view144 v;if(!read_window(id,&v))return 0;
 if(capacity<=0)return 0;
 if(!text)return fail(87);
 int n=0;
 while(n<capacity-1&&v.description.title[n]){text[n]=v.description.title[n];n++;}
 text[n]=0;return n;
}
static int WINAPI text_length(unsigned id){
 wui_view144 v;if(!read_window(id,&v))return 0;
 int n=0;while(v.description.title[n])n++;
 return n;
}
