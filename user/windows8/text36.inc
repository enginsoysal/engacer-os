/* Each device context holds its selection until replacement or release. */
#include "font-choice36.h"
static unsigned query_font36(unsigned em,ui_font_metrics148 *metrics){
 return bridge.call(WUI_FONT148,em,metrics);
}
static unsigned WINAPI create_font36(const logfont148 *input){
 if(!input)return fail(998);
 ui_font_metrics148 metrics;
 unsigned error=font_choice36(*input,query_font36,&metrics);
 if(error)return fail(error);
 image36 *f=make_image(FONT36,0,metrics.em);
 return f?f->id:0;
}
static unsigned WINAPI current_object36(unsigned dc,unsigned kind){
 image36 *d=find_image(dc,DC36);if(!d)return 0;
 if(kind!=6)return fail(50);
 return d->font?d->font->id:STOCK_FONT36;
}
static unsigned WINAPI select_object36(unsigned dc,unsigned id){
 image36 *d=find_image(dc,DC36);if(!d)return 0;
 image36 *font=id==STOCK_FONT36?0:find_image(id,FONT36);
 if(!font&&id!=STOCK_FONT36)return 0;
 unsigned old=d->font?d->font->id:STOCK_FONT36;
 if(d->font)d->font->count--;
 if(font)font->count++;
 d->font=font;
 return old;
}
static int make_text(const u16 *s,int n,wui_draw144 *d,const image36 *dc){
 if(n<0||n>159||(!s&&n))return fail(87);
 unsigned at=0;
 for(int i=0;i<n;i++){
  u32 c=s[i];
  if(!c)return fail(50);
  if(c>=0xd800&&c<=0xdbff){
   if(++i>=n||s[i]<0xdc00||s[i]>0xdfff)return fail(1113);
   c=0x10000+((c-0xd800)<<10)+s[i]-0xdc00;
  }else if(c>=0xdc00&&c<=0xdfff)return fail(1113);
  if(c<128)d->text[at++]=(char)c;
  else{
   if(c<2048)d->text[at++]=(char)(192|(c>>6));
   else{
    if(c<65536)d->text[at++]=(char)(224|(c>>12));
    else{d->text[at++]=(char)(240|(c>>18));d->text[at++]=(char)(128|((c>>12)&63));}
    d->text[at++]=(char)(128|((c>>6)&63));
   }
   d->text[at++]=(char)(128|(c&63));
  }
 }
 d->text[at]=0;d->bounds.height=dc->font?dc->font->height:16;
 return 1;
}
static int WINAPI extent(unsigned dc,const u16 *s,int n,int *size){
 if(!size)return fail(87);
 image36 *d=find_image(dc,DC36);if(!d)return 0;
 union {wui_draw144 draw;int size[2];} data={0};
 if(!make_text(s,n,&data.draw,d)||!bridge.call(WUI_MEASURE144,0,&data))return 0;
 size[0]=data.size[0];size[1]=data.size[1];return 1;
}
static unsigned WINAPI text_color(unsigned dc,u32 c){
 image36 *d=find_image(dc,DC36);if(!d)return UINT32_MAX;
 unsigned old=d->foreground;d->foreground=c&0xffffff;return old;
}
static unsigned WINAPI bk_color(unsigned dc,u32 c){
 image36 *d=find_image(dc,DC36);if(!d)return UINT32_MAX;
 unsigned old=d->background;d->background=c&0xffffff;return old;
}
static int WINAPI bk_mode(unsigned dc,int mode){
 image36 *d=find_image(dc,DC36);if(!d||mode<1||mode>2)return fail(87);
 int old=d->mode;d->mode=mode;return old;
}
static int WINAPI text_out(unsigned dc,int x,int y,const u16 *s,int n){
 image36 *d=find_image(dc,DC36);if(!d)return 0;
 window36 *w=lookup(d->owner);if(!w)return fail(1400);
 wui_draw144 cmd={.kind=2,.color=mask_color36(d->foreground,0),.bounds={x,y,0,16},.clip=d->clip};
 if(!make_text(s,n,&cmd,d))return 0;
 if(d->mode==2){
  int size[2];if(!extent(dc,s,n,size))return 0;
  wui_draw144 background={.kind=1,.color=mask_color36(d->background,0),.bounds={x,y,size[0],size[1]},.clip=d->clip};
  if(!bridge.call(WUI_DRAW144,w->native,&background))return 0;
 }
 return bridge.call(WUI_DRAW144,w->native,&cmd);
}
#include <engine/text-layout36.h>
static int WINAPI draw_text(unsigned dc,const u16 *s,int n,rect36 *r,unsigned flags){
 image36 *d=find_image(dc,DC36);if(!d)return 0;
 if(!r)return fail(998);
 if(n< -1||n>159||(!s&&n))return fail(87);
 if(n==-1){n=0;while(n<160&&s[n])n++;if(n>=160)return fail(206);}
 u16 line[160];int count=single_line36(s,n,flags,line);
 if(count<0)return fail(50);
 int size[2];if(!extent(dc,line,count,size))return 0;
 layout36 box={r->left,r->top,r->right,r->bottom};
 int x,y;
 if(!text_origin36(box,flags,size,&x,&y))return fail(87);
 if(flags&0x400){r->right=x;r->bottom=y;return size[1];}
 wui_rect144 saved=d->clip;
 if(!(flags&0x100))d->clip=text_clip36(saved,box);
 int ok=text_out(dc,x,y,line,count);d->clip=saved;
 return ok?size[1]:0;
}
