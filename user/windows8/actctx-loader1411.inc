/* A context-free image is the only supported activation-context source here. */
unsigned pe8_empty_activation_context(uint64_t selector,unsigned flags){
 lock_enter142(&loader_lock142);
 int index=-1;
 if(flags==16){
  for(unsigned i=0;i<MODULES141;++i){
   module141 *m=modules141+i;
   uint64_t base=(uint64_t)(uintptr_t)m->base;
   if(m->state==2&&selector>=base&&selector-base<m->size){index=(int)i;break;}
  }
 }else if(flags==8||!selector){
  index=slot141(flags==8?selector:pe8_main());
 }
 unsigned error=87;
 if(index>=0){
  module141 *m=modules141+index;
  resource_image144 image={m->base,m->size,m->resources,m->resource_bytes};
  resource_key144 type={.numeric=1,.id=24},name={.numeric=1,.id=m->dll?2:1};
  resource_result144 manifest;
  unsigned status=resource_find144(&image,&type,&name,0x409,0,&manifest);
  if(status>=1812&&status<=1815){
   char sidecar[256];
   w8_file_info info;
   unsigned length=len8(m->path);
   if(length+sizeof(".manifest")>sizeof(sidecar))error=206;
   else{
    copy8(sidecar,m->path,sizeof(sidecar));
    append8(sidecar,".manifest",sizeof(sidecar));
    int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,0,15,(uint64_t)(uintptr_t)sidecar,
                                   (uint64_t)(uintptr_t)&info,0);
    error=result==-2?0:result<0?(unsigned)-result:50;
   }
  }else error=status?status:50;
 }
 lock_leave142(&loader_lock142);
 return error;
}
