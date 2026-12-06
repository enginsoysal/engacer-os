/* One fixed-function texture stage with two-dimensional sampling. */
static int MS d3d9_set_texture(d3d9_device *device,unsigned stage,d3d9_texture *texture)
{
 if(!d3d9_same_thread(device)||stage||
    (texture&&(texture->object.vtable!=d3d9_texture_methods||texture->device!=device||texture->pool)))
  return D3D9_INVALID;
 if(texture==device->bound_texture)return 0;
 d3d9_texture_unbind(device);
 if(texture){
  lock_enter142(&d3d9_texture_refs);
  texture->bound=1;
  device->bound_texture=texture;
  lock_leave142(&d3d9_texture_refs);
 }
 return 0;
}

static int MS d3d9_get_texture(d3d9_device *device,unsigned stage,d3d9_texture **out)
{
 if(!d3d9_same_thread(device)||stage||!out||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=device->bound_texture;
 if(*out)d3d9_addref(&(*out)->object);
 return 0;
}

static int d3d9_sampler_value(unsigned state,unsigned value)
{
 switch(state){
 case 1:case 2:return value==1||value==3; /* Wrap or clamp. */
 case 5:case 6:return value==1||value==2; /* Point or linear. */
 case 7:return value<=1;               /* No mip selection or point mip. */
 case 9:return value<D3D9_MAX_MIP_LEVELS;
 default:return 0;
 }
}

static int MS d3d9_set_sampler(d3d9_device *device,unsigned slot,unsigned state,unsigned value)
{
 if(!d3d9_same_thread(device)||slot||!d3d9_sampler_value(state,value))return D3D9_INVALID;
 device->sampler[state]=value;
 return 0;
}

static int MS d3d9_get_sampler(d3d9_device *device,unsigned slot,unsigned state,unsigned *out)
{
 if(!d3d9_same_thread(device)||slot||!out||state>=14||
    !d3d9_sampler_value(state,device->sampler[state])||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=device->sampler[state];
 return 0;
}

static int MS d3d9_set_stage(d3d9_device *device,unsigned stage,unsigned state,unsigned value)
{
 if(!d3d9_same_thread(device)||stage||!state||state>6||
    ((state==1||state==4)?value<1||value>4:value>2))return D3D9_INVALID;
 device->texture_stage[state]=value;
 return 0;
}

static int MS d3d9_get_stage(d3d9_device *device,unsigned stage,unsigned state,unsigned *out)
{
 if(!d3d9_same_thread(device)||stage||!state||state>6||!out||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=device->texture_stage[state];
 return 0;
}

typedef struct {
 const d3d9_device *device;
 const uint32_t *pixels;
 unsigned width,height,linear;
} d3d9_sampler_draw;

static unsigned d3d9_texel_index(int index,unsigned extent,unsigned address)
{
 if(address==3){
  if(index<0)return 0;
  return (unsigned)index<extent?(unsigned)index:extent-1;
 }
 int wrapped=index%(int)extent;
 return (unsigned)(wrapped<0?wrapped+(int)extent:wrapped);
}

static __attribute__((target("sse2"))) int d3d9_floor(double value)
{
 int whole=(int)value;
 return whole-(value<whole);
}

static __attribute__((target("sse2"))) uint32_t d3d9_sample_texel(const d3d9_sampler_draw *s,
                                                                double u,double v)
{
 double x=u*s->width,y=v*s->height;
 if(s->linear){x-=0.5;y-=0.5;}
 int ix=d3d9_floor(x),iy=d3d9_floor(y);
 unsigned x0=d3d9_texel_index(ix,s->width,s->device->sampler[1]);
 unsigned y0=d3d9_texel_index(iy,s->height,s->device->sampler[2]);
 uint32_t a=s->pixels[y0*s->width+x0];
 if(!s->linear)return a;
 unsigned x1=d3d9_texel_index(ix+1,s->width,s->device->sampler[1]);
 unsigned y1=d3d9_texel_index(iy+1,s->height,s->device->sampler[2]);
 uint32_t b=s->pixels[y0*s->width+x1],c=s->pixels[y1*s->width+x0],d=s->pixels[y1*s->width+x1];
 unsigned fx=(unsigned)((x-ix)*256),fy=(unsigned)((y-iy)*256);
 uint32_t color=0;
 for(unsigned shift=0;shift<32;shift+=8){
  unsigned top=((a>>shift)&255)*(256-fx)+((b>>shift)&255)*fx;
  unsigned bottom=((c>>shift)&255)*(256-fx)+((d>>shift)&255)*fx;
  color|=((top*(256-fy)+bottom*fy+32768)>>16)<<shift;
 }
 return color;
}

static unsigned d3d9_stage_component(unsigned op,unsigned a,unsigned b,unsigned diffuse)
{
 switch(op){
 case 2:return a;
 case 3:return b;
 case 4:return (a*b+127)/255;
 default:return diffuse;
 }
}

static __attribute__((target("sse2"))) uint32_t d3d9_texture_fragment(const void *context,
     const d3d9_screen_vertex *a,const d3d9_screen_vertex *b,const d3d9_screen_vertex *c,
     int64_t w0,int64_t w1,int64_t w2,uint32_t color)
{
 const d3d9_sampler_draw *s=context;
 double p=(double)w0*a->rhw,q=(double)w1*b->rhw,r=(double)w2*c->rhw;
 double total=p+q+r;
 uint32_t texel=d3d9_sample_texel(s,(p*a->u+q*b->u+r*c->u)/total,
                                 (p*a->v+q*b->v+r*c->v)/total);
 uint32_t mixed=0;
 for(unsigned shift=0;shift<32;shift+=8){
  const unsigned *stage=s->device->texture_stage+(shift==24?4:1);
  unsigned source=(texel>>shift)&255,diffuse=(color>>shift)&255;
  mixed|=d3d9_stage_component(stage[0],stage[1]==2?source:diffuse,
                              stage[2]==2?source:diffuse,diffuse)<<shift;
 }
 return s->device->target.format==D3D9_XRGB?mixed|0xff000000u:mixed;
}

static __attribute__((target("sse2"))) double d3d9_abs_double(double value)
{
 return value<0?-value:value;
}

static __attribute__((target("sse2"))) int d3d9_draw_textured(d3d9_device *device,
                                          d3d9_screen_vertex *v,const uint32_t input[3][7])
{
 d3d9_texture *texture=device->bound_texture;
 for(unsigned i=0;i<3;++i){
  if((input[i][5]&0x7fffffffu)>0x47800000u||
     (input[i][6]&0x7fffffffu)>0x47800000u)return 0;
  memcpy(&v[i].u,&input[i][5],4);
  memcpy(&v[i].v,&input[i][6],4);
  memcpy(&v[i].rhw,&input[i][3],4);
 }
 int64_t area=d3d9_edge(v[0],v[1],v[2].x,v[2].y);
 if(!area)return 1;
 double scale=256.0/d3d9_abs_double((double)area);
 double du1=v[1].u-v[0].u,du2=v[2].u-v[0].u;
 double dv1=v[1].v-v[0].v,dv2=v[2].v-v[0].v;
 double dx1=v[1].x-v[0].x,dx2=v[2].x-v[0].x;
 double dy1=v[1].y-v[0].y,dy2=v[2].y-v[0].y;
 double rho_x=scale*(d3d9_abs_double(du1*dy2-du2*dy1)*texture->mip[0].width+
                    d3d9_abs_double(dv1*dy2-dv2*dy1)*texture->mip[0].height);
 double rho_y=scale*(d3d9_abs_double(du2*dx1-du1*dx2)*texture->mip[0].width+
                    d3d9_abs_double(dv2*dx1-dv1*dx2)*texture->mip[0].height);
 double rho=rho_x>rho_y?rho_x:rho_y;
 unsigned filter=device->sampler[rho>1?6:5],level=device->sampler[9];
 if(device->sampler[7]){
  for(unsigned candidate=0;rho>1.4142135623730951&&candidate<texture->levels-1;rho*=0.5){
   ++candidate;
   if(candidate>level)level=candidate;
  }
 }
 if(level>=texture->levels)level=texture->levels-1;
 const d3d9_mip_level *mip=&texture->mip[level];
 d3d9_sampler_draw draw={device,texture->pixels+mip->offset,mip->width,mip->height,filter==2};
 d3d9_surface *target=&device->target;
 return d3d9_triangle(target->pixels,target->width,target->height,v[0],v[1],v[2],
                      device->cull,device->depth_enabled?device->depth:0,
                      device->depth_compare,device->depth_write,d3d9_texture_fragment,&draw,
                      &device->viewport.rectangle);
}
