/* Direct-colour IWICBitmapSource adapter. Keep the original COM source
 * alive, pull one bounded row at a time and propagate the source HRESULT. */
typedef struct {int x,y,width,height;} wic_rect36;
typedef struct wic_bitmap36 wic_bitmap36;
typedef struct {
 unsigned (MS *query)(wic_bitmap36*,const void*,void**);
 unsigned (MS *add)(wic_bitmap36*);
 unsigned (MS *release)(wic_bitmap36*);
 unsigned (MS *size)(wic_bitmap36*,unsigned*,unsigned*);
 unsigned (MS *format)(wic_bitmap36*,uint8_t*);
 unsigned (MS *resolution)(wic_bitmap36*,void*,void*);
 unsigned (MS *palette)(wic_bitmap36*,void*);
 unsigned (MS *copy)(wic_bitmap36*,const wic_rect36*,unsigned,unsigned,uint8_t*);
} wic_methods36;
struct wic_bitmap36 {
 const wic_methods36 *methods;
 wic_bitmap36 *source;
 unsigned refs,from,to;
 uint8_t guid[16];
};
enum { WIC_RED36=8,WIC_ALPHA36=16,WIC_PRE36=32 };
static unsigned wic_layout36(const uint8_t *g){
 static const uint8_t base[]={0x24,0xc3,0xdd,0x6f,3,0x4e,0xfe,0x4b,0xb1,0x85,0x3d,0x77,0x76,0x8d,0xc9};
 static const uint8_t rgba[]={0x2d,0xad,0xc7,0xf5,0x8d,0x6a,0xdd,0x43,0xa7,0xa8,0xa2,0x99,0x35,0x26,0x1a,0xe9};
 static const uint8_t prgba[]={0x50,0xa6,0xc4,0x3c,0x27,0xa5,0x37,0x4d,0xa9,0x16,0x31,0x42,0xc7,0xeb,0xed,0xba};
 if(!memcmp(g,rgba,16))return 4|WIC_RED36|WIC_ALPHA36;
 if(!memcmp(g,prgba,16))return 4|WIC_RED36|WIC_ALPHA36|WIC_PRE36;
 if(!memcmp(g,base,15))switch(g[15]){
 case 8:return 1;
 case 12:return 3;
 case 13:return 3|WIC_RED36;
 case 14:return 4;
 case 15:return 4|WIC_ALPHA36;
 case 16:return 4|WIC_ALPHA36|WIC_PRE36;
 }
 return 0;
}
static unsigned MS wic_add36(wic_bitmap36 *b){return __atomic_add_fetch(&b->refs,1,__ATOMIC_RELAXED);}
static unsigned MS wic_release36(wic_bitmap36 *b){
 unsigned n=__atomic_sub_fetch(&b->refs,1,__ATOMIC_ACQ_REL);
 if(!n){b->source->methods->release(b->source);free8(b);}
 return n;
}
static unsigned MS wic_query36(wic_bitmap36 *b,const void *iid,void **out){
 static const uint8_t bitmap[]={0x20,1,0,0,0xf2,0xa8,0x77,0x48,0xba,0x0a,0xfd,0x2b,0x66,0x45,0xfb,0x94};
 static const uint8_t unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!out)return 0x80004003u;
 *out=0;
 if(!iid)return 0x80070057u;
 if(memcmp(iid,bitmap,16)&&memcmp(iid,unknown,16))return 0x80004002u;
 wic_add36(b);*out=b;return 0;
}
static unsigned MS wic_size36(wic_bitmap36 *b,unsigned *w,unsigned *h){
 return b->source->methods->size(b->source,w,h);
}
static unsigned MS wic_format36(wic_bitmap36 *b,uint8_t *out){
 if(!out)return 0x80070057u;
 memcpy(out,b->guid,16);return 0;
}
static unsigned MS wic_dpi36(wic_bitmap36 *b,void *x,void *y){
 return b->source->methods->resolution(b->source,x,y);
}
static unsigned MS wic_palette36(wic_bitmap36 *b,void *p){
 if(!b->from)return b->source->methods->palette(b->source,p);
 return p?0x88982f45u:0x80070057u;
}
static unsigned wic_channel36(unsigned v,unsigned alpha,unsigned from,unsigned to){
 if(!((from^to)&WIC_PRE36))return v;
 if(to&WIC_PRE36)return (v*alpha+127)/255;
 if(!alpha)return 0;
 /* Unpremultiplication truncates, unlike the forward conversion. */
 v=(v*255)/alpha;return v>255?255:v;
}
static unsigned MS wic_copy36(wic_bitmap36 *b,const wic_rect36 *rect,unsigned stride,unsigned size,uint8_t *out){
 if(!out)return 0x80070057u;
 if(!b->from)return b->source->methods->copy(b->source,rect,stride,size,out);
 unsigned width=0,height=0,hr=wic_size36(b,&width,&height);
 if(hr&0x80000000u)return hr;
 if(width>INT32_MAX||height>INT32_MAX)return 0x88982f05u;
 wic_rect36 r=rect?*rect:(wic_rect36){0,0,(int)width,(int)height};
 if(r.x<0||r.y<0||r.width<=0||r.height<=0||
    (unsigned)r.x+(unsigned)r.width>width||(unsigned)r.y+(unsigned)r.height>height)return 0x80070057u;
 unsigned from=b->from,to=b->to,src=from&7,dst=to&7;
 uint64_t row=(uint64_t)r.width*src,bytes=(uint64_t)r.width*dst;
 if(stride<bytes||row>UINT32_MAX)return 0x80070057u;
 if((uint64_t)(r.height-1)*stride+bytes>size)return 0x88982f8cu;
 uint8_t *tmp=alloc8(row);
 if(!tmp)return 0x8007000eu;
 int height_left=r.height;r.height=1;
 for(;height_left;--height_left,++r.y){
  hr=b->source->methods->copy(b->source,&r,(unsigned)row,(unsigned)row,tmp);
  if(hr&0x80000000u)break;
  for(unsigned i=0;i<(unsigned)r.width;++i){
   const uint8_t *p=tmp+i*src;
   uint8_t *q=out+i*dst;
   unsigned alpha=(from&WIC_ALPHA36)?p[3]:255;
   q[1]=(uint8_t)wic_channel36(p[src==1?0:1],alpha,from,to);
   q[(to&WIC_RED36)?0:2]=(uint8_t)wic_channel36(p[src==1||(from&WIC_RED36)?0:2],alpha,from,to);
   q[(to&WIC_RED36)?2:0]=(uint8_t)wic_channel36(p[src==1?0:(from&WIC_RED36)?2:0],alpha,from,to);
   if(dst==4)q[3]=(to&WIC_ALPHA36)?(uint8_t)alpha:255;
  }
  if(height_left>1)out+=stride;
 }
 free8(tmp);return hr;
}
static unsigned MS wic_convert36(const uint8_t *format,wic_bitmap36 *source,wic_bitmap36 **out){
 static const wic_methods36 methods={wic_query36,wic_add36,wic_release36,wic_size36,
                                      wic_format36,wic_dpi36,wic_palette36,wic_copy36};
 if(!out)return 0x80070057u;
 *out=0;
 if(!format||!source)return 0x80070057u;
 uint8_t actual[16];
 unsigned hr=source->methods->format(source,actual);
 if(hr&0x80000000u)return hr;
 /* Even an identity conversion has its own COM lifetime. Pass through
  * the source pixels verbatim, including unused channels and padding. */
 unsigned from=0,to=0;
 if(memcmp(actual,format,16)){
  from=wic_layout36(actual);to=wic_layout36(format);
  if(!from||to<3)return 0x88982f80u;
 }
 wic_bitmap36 *b=alloc8(sizeof(*b));
 if(!b)return 0x8007000eu;
 *b=(wic_bitmap36){.methods=&methods,.source=source,.refs=1,.from=from,.to=to};
 memcpy(b->guid,format,16);
 source->methods->add(source);*out=b;return 0;
}
