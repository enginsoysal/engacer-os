/* A driver-created request owns its empty IRP independently of any
 * delivered file or queue request. Its target is checked again on send. */
static int32_t MS wdf_request_create1413(wdf1413_globals *globals,
 const wdf1413_object_attributes *attributes,uint64_t target,uint64_t *result){
 if(!wdf_object_scope1413(globals)||!interface_access1413(result,sizeof(*result),2))
  return wdf_invalid1413;
 *result=0;
 if(target){
  const wdf_object1413 *device=wdf_object_find1413(target);
  if(!device||device->closing||
     (device->kind!=WDF_OBJECT_USB_TARGET1413&&device->kind!=WDF_OBJECT_USB_PIPE1413&&
      device->kind!=WDF_OBJECT_LOCAL_TARGET1413))
   return (int32_t)0xc0000008u;
 }
 wdf1413_owned_request *request=calloc8(1,sizeof(*request));
 if(!request)return (int32_t)0xc000009au;
 uint64_t handle=0;
 int32_t status=wdf_object_make1413(globals,attributes,&handle,WDF_OBJECT_REQUEST1413);
 if(status<0){
  free8(request);
  return status;
 }
 request->target=target;
 request->irp.type=6;
 unsigned stack_count=target?2:1;
 request->irp.size=sizeof(request->irp)+stack_count*sizeof(*request->stacks);
 request->irp.stack_count=stack_count;
 request->irp.current_location=stack_count+1;
 request->irp.current_stack=(uintptr_t)(request->stacks+stack_count);
 wdf_object_find1413(handle)->request=request;
 *result=handle;
 return 0;
}

static wdm1413_irp *MS wdf_request_irp1413(wdf1413_globals *globals,uint64_t handle){
 if(!wdf_object_scope1413(globals))return 0;
 const wdf_object1413 *object=wdf_object_find1413(handle);
 return object&&!object->closing&&object->kind==WDF_OBJECT_REQUEST1413?&object->request->irp:0;
}
