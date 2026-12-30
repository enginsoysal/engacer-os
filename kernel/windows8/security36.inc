/* File data restrictions shared by both Windows ABIs. The only supported
 * trustee here is Everyone. Never silently drop other principals, ACEs or
 * inheritance semantics. The ordinary path grants remain mandatory. */
static unsigned decode_dacl36(uint64_t address,unsigned narrow,unsigned *mask){
 uint32_t header=0;
 if(!address)return 87;
 if(user8(address,&header,4,0))return 998;
 if((header&0xffff)!=1)return 1338;
 if(header&~0x80040001u)return 50;
 if(!(header&0x40000u))return 50;
 uint64_t acl=0;
 if(header&0x80000000u){
  uint32_t offset=0;
  if(user8(address+16,&offset,4,0))return 998;
  if(offset&&(offset<20||(offset&3)||address+offset<address||
              (narrow&&address+offset>UINT32_MAX)))return 1338;
  if(offset)acl=address+offset;
 }else if(user8(address+(narrow?16:32),&acl,narrow?4:8,0))return 998;
 if(!acl){*mask=0;return 0;}
 uint16_t fields[4];
 if(user8(acl,fields,8,0))return 998;
 if((fields[0]!=2&&fields[0]!=4)||fields[1]<8||(fields[1]&3)||fields[3])return 1336;
 unsigned count=fields[2];
 if(!count){*mask=3;return 0;}
 if(count>2)return 50;
 if(fields[1]<8+20*count)return 1336;
 unsigned deny=0;
 for(unsigned i=0;i<count;++i){
  uint32_t ace[5];
  if(user8(acl+8+i*20,ace,sizeof(ace),0))return 998;
  unsigned type=ace[0]&255;
  if((ace[0]>>16)!=20||(ace[0]&0xff00)||ace[2]!=0x101||ace[3]!=0x01000000||ace[4])return 50;
  if(i+1==count){
   if(type||ace[1]!=0x10000000u)return 50;
  }else{
   if(type!=1||(ace[1]!=1&&ace[1]!=6&&ace[1]!=7))return 50;
   deny=(ace[1]&1)|((ace[1]&6)?2u:0u);
  }
 }
 *mask=deny;return 0;
}
static unsigned encode_dacl36(unsigned mask,uint64_t out,unsigned capacity,uint64_t needed){
 uint32_t sd[17]={0x80040001u};
 unsigned bytes=20;
 if(mask){
  bytes=68;
  sd[4]=20;sd[5]=0x00300002;sd[6]=2;
  sd[7]=0x00140001;sd[8]=(mask&1)|((mask&2)?6u:0u);
  sd[9]=sd[14]=0x101;sd[10]=sd[15]=0x01000000;
  sd[12]=0x00140000;sd[13]=0x10000000;
 }
 if(!needed||user8(needed,&bytes,4,1))return 998;
 if(capacity<bytes)return 122;
 return user8(out,sd,bytes,1)?998:0;
}
static unsigned file_dacl36(unsigned change,const char *path,uint64_t descriptor,
                            unsigned capacity,uint64_t needed,unsigned narrow){
 if(!path_content1410(path)||(change&&!path8(path,1)))return 5;
 const v6_entry *file=find8(path);
 if(!file)return 2;
 if(file->kind!=1)return 50;
 unsigned mask=0;
 if(!change){
  unsigned status=v6_get_denied36(m6_volume(),path,&mask);
  if(status)return status==V6_NOTFOUND?2:87;
  return encode_dacl36(mask,descriptor,capacity,needed);
 }
 unsigned error=decode_dacl36(descriptor,narrow,&mask);
 if(error)return error;
 for(unsigned i=0;i<FILE_OBJECTS143;++i){
  file_object143 *object=file_objects143[i];
  if(object&&equal8(object->path,path)&&(object->dirty||object->delete_pending))return 32;
 }
 unsigned status=v6_set_denied36(m6_volume(),path,mask);
 if(!status)return 0;
 if(status==V6_ACCESS)return 5;
 if(status==V6_RO)return 19;
 if(status==V6_BUSY)return 32;
 if(status==V6_IO)return 1117;
 return 87;
}

static unsigned file_security36(unsigned change,uint64_t name,uint64_t descriptor,
                                unsigned capacity,uint64_t needed,unsigned narrow){
 w8_path_result143 resolved;
 int64_t result=path_user_resolve1410(name,0,&resolved,0);
 if(result)return (unsigned)-result;
 const char *path=resolved.native;
 return file_dacl36(change,path,descriptor,capacity,needed,narrow);
}
static unsigned grant_dacl36(file8 *grant,file_object143 *object,unsigned change,
                             uint64_t descriptor,uint64_t capacity,uint64_t needed){
 if(!(grant->access&(change?W8_FILE_WRITE_DAC36:W8_FILE_READ_CONTROL36)))return 5;
 if(object->installation&&(object->installation!=file_installation35(object->path)||
    !app_context_current1410(spaces142[active_space142])))return 5;
 if(object->delete_pending)return 303;
 if(capacity>UINT32_MAX||(change&&(capacity||needed)))return 87;
 return file_dacl36(change,object->path,descriptor,(unsigned)capacity,needed,0);
}
