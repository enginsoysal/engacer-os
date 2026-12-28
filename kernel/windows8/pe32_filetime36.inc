/* Share the same file object and durable metadata commit as Win64.
 * Check every output before the first write. Optional inputs preserve
 * the corresponding fields, including on an unaligned i386 stack. */
static uint32_t pe32_filetime36(unsigned set,const uint32_t *args){
 int slot=file_handle143(args[0]);
 if(slot<0)return pe32_error1410(6,0);
 file8 *grant=files8+slot;
 if(set){
  if(!(grant->access&18u)||!path8(grant->path,1))return pe32_error1410(5,0);
 }else if(!(grant->access&8u))return pe32_error1410(5,0);
 file_object143 *object=file_objects143[grant->object];
 w8_file_info info={0};
 info.attributes=object->metadata.attributes;
 memcpy(info.time,object->metadata.times,sizeof(info.time));
 for(unsigned i=0;i<3;i++){
  uint32_t p=args[i+1];
  if(p&&!user_access142(p,8,set?1:2))return pe32_error1410(998,0);
 }
 for(unsigned i=0;i<3;i++){
  uint32_t p=args[i+1];
  if(p&&user8(p,info.time+i,8,!set))return pe32_error1410(998,0);
 }
 if(set){
  unsigned error=file_set_metadata143(object,&info);
  if(error)return pe32_error1410(error,0);
 }
 return 1;
}
