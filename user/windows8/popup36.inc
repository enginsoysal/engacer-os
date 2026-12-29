/* Menu overlay on a live owner. The kernel routes actual input and
 * the message loop never manufactures a command for an empty selection. */
static int draw_menu36(unsigned id,menu36 *menu,unsigned top,int selected,unsigned rows,int width){
 window36 *w=lookup(id);if(!w)return fail(1400);
 unsigned dc=get_dc(id);if(!dc)return 0;
 wui_draw144 clear={.kind=3};
 rect36 client={0,0,width,(int)rows*24+2};
 int ok=bridge.call(WUI_DRAW144,w->native,&clear)&&fill_rect(dc,&client,16);
 bk_mode(dc,1);
 entry36 *i=menu_item36(menu,top,1);
 for(unsigned row=0;i&&row<rows&&ok;row++,i=i->next){
  int y=1+24*row;
  if(i->type&0x800){
   rect36 line={6,y+11,width-6,y+12};ok=fill_rect(dc,&line,17);continue;
  }
  int active=(int)(row+top)==selected;
  rect36 r={1,y,width-1,y+24};
  if(active)ok=fill_rect(dc,&r,14);
  text_color(dc,i->state&3?0x808080:active?0xffffff:0);
  r.left=24;r.right=width-22;
  if(ok&&i->text[0])ok=!!draw_text(dc,i->text,-1,&r,0x24);
  if(ok&&(i->state&8))ok=text_out(dc,6,y+4,u"*",1);
  if(ok&&i->submenu)ok=text_out(dc,width-16,y+4,u">",1);
 }
 release_dc(id,dc);return ok;
}
static int WINAPI foreground36(unsigned id){
 window36 *w=lookup(id);if(!w)return fail(1400);
 return bridge.call(WUI_FOREGROUND148,w->native,0);
}
static unsigned WINAPI track36(unsigned handle,unsigned flags,int x,int y,int reserved,unsigned owner,const void *exclude){
 if(reserved)return fail(87);
 if(exclude||flags&~0x182u)return fail(50);
 menu36 *menu=find_menu36(handle);if(!menu)return fail(1401);
 int pt[2]={x,y},area[4];
 if(!to_client(owner,pt)||!client_rect(owner,area))return 0;
 if(!menu->count||area[2]<48||area[3]<32)return fail(87);
 unsigned rows=(area[3]-4)/24;
 if(rows>28)rows=28;
 if(rows>menu->count)rows=menu->count;
 int width=area[2]<300?area[2]:300,height=(int)rows*24+4;
 x=pt[0]<0?0:pt[0]>area[2]-width?area[2]-width:pt[0];
 y=pt[1]<0?0:pt[1]>area[3]-height?area[3]-height:pt[1];
 /* Focus on the overlay alone is insufficient if a sibling root
  * still owns the foreground on the native desktop. */
 window36 *top_window=lookup(owner);
 while(top_window&&top_window->parent)top_window=lookup(top_window->parent);
 if(!top_window||!foreground36(top_window->id))return 0;
 unsigned id=create(8,u"static",0,0x50800000,x,y,width,height,owner,0,0,0);
 if(!id)return 0;
 uint64_t previous=0,capture=0,native=lookup(id)->native;
 unsigned command=0,top=0,depth=0,root=handle;
 struct {unsigned menu,top;int row;} history[32];
 int selected=-1,dirty=1;
 if(!bridge.call(WUI_FOCUS144,native,&previous))goto done;
 if(!bridge.call(WUI_CAPTURE144,native,&capture))goto restore;
 for(;;){
  menu=find_menu36(handle);if(!menu||!menu->count||!lookup(id))break;
  if(dirty&&!draw_menu36(id,menu,top,selected,rows,width-2))break;
  dirty=0;
  msg36 m;int rc=get_msg(&m,0,0,0);
  if(rc<=0){if(!rc)post_quit((int)m.wp);break;}
  if(m.window!=id){dispatch(&m);continue;}
  if(m.msg==0xf){validate(id,0);dirty=1;continue;}
  if(m.msg==0x10||m.msg==0x215)break;
  int choose=0;
  if(m.msg==0x100){
   if(m.wp==27)break;
   if(m.wp==37&&depth){
    depth--;handle=history[depth].menu;top=history[depth].top;
    selected=history[depth].row;dirty=1;continue;
   }
   if(m.wp==38||m.wp==40||m.wp==36||m.wp==35){
    int step=m.wp==38||m.wp==35?-1:1;
    int pos=m.wp==36?-1:m.wp==35?(int)menu->count:selected;
    for(unsigned n=0;n<menu->count;n++){
     pos+=step;if(pos<0)pos=menu->count-1;if(pos>=(int)menu->count)pos=0;
     entry36 *i=menu_item36(menu,pos,1);
     if(i&&!(i->type&0x800)&&!(i->state&3)){selected=pos;break;}
    }
    if(selected>=0){
     if((unsigned)selected<top)top=selected;
     if((unsigned)selected>=top+rows)top=selected+1-rows;
     dirty=1;
    }
   }
   choose=m.wp==13||m.wp==39;
  }else if(m.msg==0x200||m.msg==0x201||m.msg==0x202||
           ((flags&2)&&(m.msg==0x204||m.msg==0x205))){
   int mx=(int16_t)m.lp,my=(int16_t)(m.lp>>16);
   int hit=mx>=0&&mx<width-2&&my>=1&&my<height-3?(int)top+(my-1)/24:-1;
   if(hit>=(int)menu->count)hit=-1;
   if(hit!=selected){selected=hit;dirty=1;}
   if(hit<0&&(m.msg==0x201||m.msg==0x204))break;
   choose=m.msg==0x202||m.msg==0x205;
  }
  if(!choose||selected<0)continue;
  entry36 *i=menu_item36(menu,selected,1);
  if(!i||(i->state&3)||(i->type&0x800))continue;
  if(!i->submenu){command=i->id;break;}
  if(depth==32){fail(1816);break;}
  history[depth].menu=handle;history[depth].top=top;history[depth++].row=selected;
  handle=i->submenu;top=0;selected=-1;dirty=1;
 }
 bridge.call(WUI_CAPTURE144,capture,0);
restore:
 bridge.call(WUI_FOCUS144,previous,0);
done:
 if(lookup(id))destroy(id);
 if(!command||flags&0x100)return command;
 window36 *w=lookup(owner);
 return (flags&0x80)||(w&&post(owner,w->system_menu==root?0x112:0x111,command,0));
}
