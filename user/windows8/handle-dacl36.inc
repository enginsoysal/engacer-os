/* A descriptor returned by GetSecurityInfo is one LocalFree allocation.
 * Only DACL information on existing native regular files is represented. */
static unsigned MS handle_get_dacl36(HANDLE handle,unsigned type,unsigned info,
                                      void **owner,void **group,void **acl,void **audit,void **out){
 (void)owner;(void)group;(void)audit;
 if(!out)return 87;
 *out=0;
 if(acl)*acl=0;
 if(type!=1||info!=4)return 50;
 if(!handle)return 6;
 unsigned needed=0;
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,handle,W8_FILE_QUERY_DACL36,0,0,(uintptr_t)&needed);
 if(result!=-122)return result<0?(unsigned)-result:13;
 if(needed<20)return 13;
 uint32_t *descriptor=alloc8(needed);
 if(!descriptor)return 8;
 result=(int64_t)sys8(W8_SYS_FILE_OP143,handle,W8_FILE_QUERY_DACL36,(uintptr_t)descriptor,
                      needed,(uintptr_t)&needed);
 if(result<0){free8(descriptor);return (unsigned)-result;}
 if(acl&&descriptor[4])*acl=(uint8_t*)descriptor+descriptor[4];
 *out=descriptor;return 0;
}
static unsigned MS handle_set_dacl36(HANDLE handle,unsigned type,unsigned info,
                                     void *owner,void *group,acl1411 *acl,void *audit){
 (void)owner;(void)group;(void)audit;
 if(type!=1||info!=4)return 50;
 if(!handle)return 6;
 security_descriptor1411 sd={.revision=1,.control=4,.dacl=acl};
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,handle,W8_FILE_SET_DACL36,(uintptr_t)&sd,0,0);
 return result<0?(unsigned)-result:0;
}
