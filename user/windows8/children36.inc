/* A control ID belongs to one immediate parent, unlike an HWND. */
static unsigned WINAPI item36(unsigned parent,int control){
 if(lookup(parent))for(unsigned i=0;i<WUI_WINDOWS144;i++){
  window36 *w=&windows[i];
  if(w->id&&w->parent==parent&&w->control==control)return w->id;
 }
 return fail(1421);
}
static int WINAPI send_item36(unsigned parent,int control,u32 msg,u32 wp,u32 lp){
 unsigned id=item36(parent,control);
 return id?message(id,msg,wp,lp):0;
}
static int WINAPI item_text36(unsigned p,int c,u16 *out,int n){
 return send_item36(p,c,0xd,n,(u32)out);
}
static int WINAPI item_set36(unsigned p,int c,const u16 *s){
 return send_item36(p,c,0xc,0,(u32)s);
}
static int WINAPI item_state36(unsigned p,int c){return send_item36(p,c,0xf0,0,0);}
static int WINAPI item_check36(unsigned p,int c,unsigned state){
 if(state>2)return fail(87);
 unsigned id=item36(p,c);if(!id)return 0;
 window36 *w=lookup(id);if(!w||w->kind!=BUTTON36)return fail(87);
 return change_check36(w,state);
}
static int child_paint36(window36 *w){
 wui_view144 view;if(!read_window(w->id,&view))return 0;
 if(!w->width||!w->height)return 1;
 unsigned dc=get_dc(w->id);if(!dc)return 0;
 wui_draw144 clear={.kind=3};
 rect36 r={0,0,(int)w->width,(int)w->height};
 int ok=bridge.call(WUI_DRAW144,w->native,&clear)&&fill_rect(dc,&r,6);
 unsigned format=0x800;
 bk_mode(dc,1);
 if(w->kind==BUTTON36){
  unsigned type=w->style&15;
  if(check_style36(type)){
   for(unsigned i=0;ok;i++){
    rect36 box;int color=check_segment36(i,r.bottom,w->checked,&box.left,&box.top,&box.right,&box.bottom);
    if(!color)break;
    ok=fill_rect(dc,&box,color);
   }
   r.left+=21;format=0x824;
  }else{
   if(ok)ok=fill_rect(dc,&r,type==1?14:17);
   r.left++;r.top++;r.right--;r.bottom--;
   if(ok)ok=fill_rect(dc,&r,16);
   format=0x825;
  }
 }else format|=w->style&3;
 if(ok&&view.description.title[0]&&r.right>r.left&&r.bottom>r.top)
  ok=!!draw_text(dc,view.description.title,-1,&r,format);
 release_dc(w->id,dc);return ok;
}
