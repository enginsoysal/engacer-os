/* Fixed-function unlit XYZ vertices, clipped before perspective division. */
typedef struct { double position[4],color[4]; } d3d9_clip_vertex;

static int d3d9_transform_index(unsigned state)
{
 switch(state){
 case 256:return 0; /* World */
 case 2:return 1;   /* View */
 case 3:return 2;   /* Projection */
 default:return -1;
 }
}

static int MS d3d9_set_transform(d3d9_device *device,unsigned state,const uint32_t *matrix)
{
 int index=d3d9_transform_index(state);
 if(!d3d9_same_thread(device)||index<0||!matrix||
    sys8(W8_SYS_ACCESS,(uintptr_t)matrix,sizeof(device->transforms[index]),1,0,0))
  return D3D9_INVALID;
 uint32_t words[16];
 memcpy(words,matrix,sizeof(words));
 for(unsigned i=0;i<16;++i)
  if((words[i]&0x7fffffffu)>=0x7f800000u)return D3D9_INVALID;
 memcpy(device->transforms[index],words,sizeof(words));
 return 0;
}

static int MS d3d9_get_transform(d3d9_device *device,unsigned state,uint32_t *matrix)
{
 int index=d3d9_transform_index(state);
 if(!d3d9_same_thread(device)||index<0||!matrix||
    sys8(W8_SYS_ACCESS,(uintptr_t)matrix,sizeof(device->transforms[index]),2,0,0))
  return D3D9_INVALID;
 memcpy(matrix,device->transforms[index],sizeof(device->transforms[index]));
 return 0;
}

static int MS d3d9_set_viewport(d3d9_device *device,const d3d9_viewport *input)
{
 if(!d3d9_same_thread(device)||!input||
    sys8(W8_SYS_ACCESS,(uintptr_t)input,sizeof(*input),1,0,0))return D3D9_INVALID;
 d3d9_viewport v=*input;
 const d3d9_raster_clip rect=v.rectangle;
 /* A viewport can extend past the target. Bound coordinates before rasterization. */
 if(!rect.width||!rect.height||(uint64_t)rect.x+rect.width>32768u||
    (uint64_t)rect.y+rect.height>32768u)return D3D9_INVALID;
 if(v.min_z==0x80000000u)v.min_z=0;
 if(v.max_z==0x80000000u)v.max_z=0;
 if(v.min_z>v.max_z||v.max_z>0x3f800000u)return D3D9_INVALID;
 device->viewport=v;
 return 0;
}

static int MS d3d9_get_viewport(d3d9_device *device,d3d9_viewport *out)
{
 if(!d3d9_same_thread(device)||!out||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=device->viewport;
 return 0;
}

static __attribute__((target("sse2"))) int d3d9_clip_input(const d3d9_device *device,
             const uint8_t *input,d3d9_clip_vertex *vertex)
{
 uint32_t words[4];
 memcpy(words,input,sizeof(words));
 for(unsigned i=0;i<3;++i){
  if((words[i]&0x7fffffffu)>=0x7f800000u)return 0;
  float component;
  memcpy(&component,&words[i],sizeof(component));
  vertex->position[i]=component;
 }
 vertex->position[3]=1;
 for(unsigned stage=0;stage<3;++stage){
  float matrix[16];
  memcpy(matrix,device->transforms[stage],sizeof(matrix));
  double result[4]={0};
  for(unsigned col=0;col<4;++col)
   for(unsigned row=0;row<4;++row)result[col]+=vertex->position[row]*matrix[row*4+col];
  memcpy(vertex->position,result,sizeof(result));
 }
 for(unsigned i=0;i<4;++i)vertex->color[i]=(words[3]>>(8*i))&255u;
 return 1;
}

static __attribute__((target("sse2"))) double d3d9_clip_distance(const d3d9_clip_vertex *vertex,
                                                                unsigned plane)
{
 const double *p=vertex->position;
 switch(plane){
 case 0:return p[3]+p[0];
 case 1:return p[3]-p[0];
 case 2:return p[3]+p[1];
 case 3:return p[3]-p[1];
 case 4:return p[2];
 default:return p[3]-p[2];
 }
}

static __attribute__((target("sse2"))) unsigned d3d9_clip_plane(const d3d9_clip_vertex *src,
                   unsigned count,d3d9_clip_vertex *out,unsigned plane)
{
 unsigned used=0;
 const d3d9_clip_vertex *prev=&src[count-1];
 double before=d3d9_clip_distance(prev,plane);
 for(unsigned i=0;i<count;++i){
  const d3d9_clip_vertex *next=&src[i];
  double after=d3d9_clip_distance(next,plane);
  if((after<0)!=(before<0)&&after!=0&&before!=0){
   double t=before/(before-after);
   for(unsigned j=0;j<4;++j){
    out[used].position[j]=prev->position[j]+t*(next->position[j]-prev->position[j]);
    out[used].color[j]=prev->color[j]+t*(next->color[j]-prev->color[j]);
   }
   ++used;
  }
  if(after>=0)out[used++]=*next;
  before=after;
  prev=next;
 }
 return used;
}

static __attribute__((target("sse2"))) int d3d9_draw_xyz(d3d9_device *device,
                                                        const uint8_t *stream,unsigned stride)
{
 /* A triangle clipped by six planes has at most nine vertices. */
 d3d9_clip_vertex vertices[2][9];
 for(unsigned i=0;i<3;++i)
  if(!d3d9_clip_input(device,stream+i*stride,&vertices[0][i]))return 0;
 unsigned count=3;
 for(unsigned plane=0;plane<6;++plane){
  count=d3d9_clip_plane(vertices[plane&1],count,vertices[1-(plane&1)],plane);
  if(count<3)return 1;
 }
 d3d9_surface *target=&device->target;
 d3d9_raster_clip vp=device->viewport.rectangle;
 float min_z,max_z;
 memcpy(&min_z,&device->viewport.min_z,4);
 memcpy(&max_z,&device->viewport.max_z,4);
 d3d9_screen_vertex screen[9];
 unsigned used=0;
 for(unsigned i=0;i<count;++i){
  d3d9_clip_vertex *v=&vertices[0][i];
  if(v->position[3]<=0)continue;
  double inv=1/v->position[3];
  double z=v->position[2]*inv;
  if(z<0)z=0;
  if(z>1)z=1;
  double depth=min_z+z*((double)max_z-min_z);
  d3d9_screen_vertex u={.x=(int32_t)(vp.x*256+(v->position[0]*inv+1)*vp.width*128+0.5),
                      .y=(int32_t)(vp.y*256+(1-v->position[1]*inv)*vp.height*128+0.5),
                      .depth=(uint16_t)(depth*UINT16_MAX+0.5)};
  for(unsigned j=0;j<4;++j)
   u.color|=(uint32_t)(v->color[j]+0.5)<<(8*j);
  if(target->format==D3D9_XRGB)u.color|=0xff000000u;
  screen[used++]=u;
 }
 for(unsigned i=2;i<used;++i)
  if(!d3d9_triangle(target->pixels,target->width,target->height,
                    screen[0],screen[i-1],screen[i],device->cull,
                    device->depth_enabled?device->depth:0,
                    device->depth_compare,device->depth_write,0,0,&vp))return 0;
 return 1;
}
