/* One actual native monitor, in the compatibility coordinate space. */
#define MONITOR_HANDLE148 UINT64_C(0x4d000001)
static HANDLE MS f_MonitorFromRect(const win_rect144*input,unsigned flags){
 if(flags>2){last8(87);return 0;}if(!input||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)input,sizeof(*input),1,0,0)){last8(998);return 0;}win_rect144 r=*input;int64_t left=r.left,right=r.right,top=r.top,bottom=r.bottom;if(right<=left||bottom<=top){right=left+1;bottom=top+1;}wui_metrics144 m;if(!window_metrics144(&m))return 0;return flags||(left<(int64_t)m.width&&right>0&&top<(int64_t)m.height&&bottom>0)?MONITOR_HANDLE148:0;
}
static HANDLE MS f_MonitorFromPoint(uint64_t point,unsigned flags){if(flags>2){last8(87);return 0;}int32_t x=(int32_t)point,y=(int32_t)(point>>32);wui_metrics144 m;if(!window_metrics144(&m))return 0;return flags||(x>=0&&y>=0&&(unsigned)x<m.width&&(unsigned)y<m.height)?MONITOR_HANDLE148:0;}
static int monitor_info148(HANDLE monitor,void*out,unsigned wide){
 if(monitor!=MONITOR_HANDLE148){last8(87);return 0;}if(!out||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,4,1,0,0)){last8(998);return 0;}unsigned bytes=*(unsigned*)out;if(bytes!=40&&bytes!=(wide?104u:72u)){last8(87);return 0;}if(sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,bytes,3,0,0)){last8(998);return 0;}wui_metrics144 m;if(!window_metrics144(&m))return 0;win_rect144*r=(void*)((uint8_t*)out+4);r[0]=(win_rect144){0,0,(int)m.width,(int)m.height};r[1]=(win_rect144){0,0,(int)m.width,(int)m.work_height};*(unsigned*)((uint8_t*)out+36)=1;if(bytes!=40){memset((uint8_t*)out+40,0,wide?64:32);if(wide)memcpy((uint8_t*)out+40,display_adapter148,sizeof(display_adapter148));else copy8((char*)out+40,"\\\\.\\DISPLAY1",32);}return 1;
}
static int MS f_GetMonitorInfoW(HANDLE monitor,void*out){return monitor_info148(monitor,out,1);}

typedef struct {
 uint32_t size;
 WCHAR name[32],description[128];
 uint32_t state;
 WCHAR device_id[128],registry_key[128];
} display_device148;
_Static_assert(sizeof(display_device148)==840,"Win64 DISPLAY_DEVICEW layout");

static int MS f_EnumDisplayDevicesW(const WCHAR *device,unsigned index,display_device148 *out,
                                    unsigned flags){
 if(index||!display_adapter_name148(device))return 0;
 if(flags){last8(50);return 0;}
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),3,0,0)||out->size!=sizeof(*out))return 0;
 wui_metrics144 metrics;
 if(!window_metrics144(&metrics)||!metrics.width||!metrics.height)return 0;
 memset(out,0,sizeof(*out));
 out->size=sizeof(*out);
 if(device){
  memcpy(out->name,u"\\\\.\\DISPLAY1\\Monitor0",sizeof(u"\\\\.\\DISPLAY1\\Monitor0"));
  memcpy(out->description,u"Engacer Display",sizeof(u"Engacer Display"));
  out->state=3;
 }else{
  memcpy(out->name,display_adapter148,sizeof(display_adapter148));
  memcpy(out->description,u"Engacer virtual display adapter",sizeof(u"Engacer virtual display adapter"));
  out->state=5;
 }
 return 1;
}

/* Win32 applications currently run in the logical coordinate space.
 * Do not turn logical pixels into a fabricated physical monitor size. */
static unsigned MS monitor_dpi36(HANDLE monitor,unsigned type,unsigned *x,unsigned *y){
 if(monitor!=MONITOR_HANDLE148||type>2||!x||!y)return 0x80070057u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)x,4,2,0,0)||sys8(W8_SYS_ACCESS,(uintptr_t)y,4,2,0,0))
  return 0x80004003u;
 wui_metrics144 metrics;
 if(!window_metrics144(&metrics))return 0x80004005u;
 if(type!=0)return 0x80070032u;
 int dx,dy;
 if(!display_cap36(&metrics,88,&dx)||!display_cap36(&metrics,90,&dy))return 0x80004005u;
 *x=(unsigned)dx;*y=(unsigned)dy;
 return 0;
}
static unsigned MS monitor_scale36(HANDLE monitor,unsigned *out){
 if(!out)return 0x80070057u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,4,2,0,0))return 0x80004003u;
 *out=100;
 wui_metrics144 metrics;
 if(!window_metrics144(&metrics)||metrics.scale<2||metrics.scale>4)return 0x80004005u;
 *out=metrics.scale*50;
 return monitor==MONITOR_HANDLE148?0:0x80070057u;
}
