/* Transport section grants separately from file, event, pipe and search
 * tokens. Do not truncate a generation into a potentially stale grant. */
static uint32_t section36(unsigned api,const uint32_t *a){
 wmap_result146 result={0};
 int64_t status;
 if(api==X86_SECTION_A36||api==X86_SECTION_W36){
  if(a[1]||a[2]==0x01000002u)return pe32_error1410(50,0);
  wmap_create146 r={.file=a[0]==UINT32_MAX?UINT64_MAX:a[0],
   .bytes=((uint64_t)a[3]<<32)|a[4],.protection=a[2]};
  if(a[5]&&!object_name36(a[5],api==X86_SECTION_W36,r.name))return 0;
  status=mapping_create_core36(r,&result,0);
  if(status<0)return pe32_error1410((unsigned)-status,0);
  if(result.handle&0x10000000u){
   mapping_close146(result.handle);
   return pe32_error1410(8,0);
  }
  return pe32_error1410(result.existed?183:0,0x90000000u|(result.handle&0xfffffffu));
 }
 if(api==X86_UNVIEW36)status=mapping_unmap146(a[0]);
 else{
  if((a[0]>>28)!=9)return pe32_error1410(6,0);
  uint64_t handle=WMAP_TAG146|(a[0]&0xfffffffu);
  if(api==X86_CLOSE_HANDLE1410)status=mapping_close146(handle);
  else{
   wmap_view146 view={.handle=handle,.access=a[1],.offset=((uint64_t)a[2]<<32)|a[3],.bytes=a[4]};
   status=mapping_view_core36(view,&result,1);
   if(status>=0)return (uint32_t)result.handle;
  }
 }
 return status<0?pe32_error1410((unsigned)-status,0):1;
}
