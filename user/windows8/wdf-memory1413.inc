/* Back WDF allocations with the same bounded, private NX pool as WDM. */
static int32_t MS wdf_memory_create1413(wdf1413_globals *globals,
 const wdf1413_object_attributes *attributes,uint32_t type,uint32_t tag,size_t length,
 uint64_t *result,void **buffer){
 if(!wdf_object_scope1413(globals)||!interface_access1413(result,sizeof(*result),2)||
    (buffer&&(!interface_access1413(buffer,sizeof(*buffer),2)||buffer==(void *)result)))
  return wdf_invalid1413;
 *result=0;
 if(buffer)*buffer=0;
 if(!length)return wdf_invalid1413;
 if(type!=0&&type!=512)return wdf_unsupported1413;
 if(!tag)tag=globals->tag?globals->tag:0x72447846u;
 void *allocation=driver_pool_allocate1413(0x40,length,tag);
 if(!allocation)return (int32_t)0xc000009au;
 uint64_t handle=0;
 int32_t status=wdf_object_make1413(globals,attributes,&handle,WDF_OBJECT_MEMORY1413);
 if(status<0){
  driver_pool_free1413(allocation,tag);
  return status;
 }
 wdf_object1413 *memory=wdf_object_find1413(handle);
 memory->memory.buffer=allocation;
 memory->memory.length=length;
 memory->memory.tag=tag;
 *result=handle;
 if(buffer)*buffer=allocation;
 return 0;
}

static void *MS wdf_memory_buffer1413(wdf1413_globals *globals,uint64_t handle,size_t *length){
 if(!wdf_object_scope1413(globals)||(length&&!interface_access1413(length,sizeof(*length),2)))
  return 0;
 const wdf_object1413 *object=wdf_object_find1413(handle);
 if(!object||object->closing||object->kind!=WDF_OBJECT_MEMORY1413)return 0;
 if(length)*length=object->memory.length;
 return object->memory.buffer;
}

static int32_t MS wdf_memory_copy_from1413(wdf1413_globals *globals,uint64_t handle,
                                           size_t offset,const void *source,size_t bytes){
 size_t capacity=0;
 uint8_t *destination=wdf_memory_buffer1413(globals,handle,&capacity);
 if(!destination||!bytes)return wdf_invalid1413;
 if(offset>capacity||bytes>capacity-offset)return (int32_t)0xc0000023u;
 if(!interface_access1413(source,bytes,1)||!interface_access1413(destination+offset,bytes,2))
  return wdf_invalid1413;
 memmove(destination+offset,source,bytes);
 return 0;
}
