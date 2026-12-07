static int32_t wdf_parse_attributes1413(const wdf1413_object_attributes *attributes,
                                        wdf1413_context_spec *result){
 *result=(wdf1413_context_spec){0};
 if(!attributes)return 0;
 if(!interface_access1413(attributes,sizeof(*attributes),1)||attributes->size!=sizeof(*attributes))
  return wdf_invalid1413;
 wdf1413_object_attributes local=*attributes;
 if(local.parent||(local.execution!=1&&local.execution!=2)||
    (local.synchronization!=1&&local.synchronization!=4))return wdf_unsupported1413;
 if((local.cleanup&&!driver_callback1413(feature_module1413,local.cleanup))||
    (local.destroy&&!driver_callback1413(feature_module1413,local.destroy)))return wdf_invalid1413;
 if(local.context){
  if(!wdf_image_access1413(local.context,sizeof(*local.context),1)||
     local.context->size!=sizeof(*local.context))return wdf_invalid1413;
  const wdf1413_context_type *type=local.context;
  if(type->get_unique||(type->unique&&type->unique!=type))return wdf_unsupported1413;
  size_t bytes=local.override?local.override:type->bytes;
  if(!type->bytes||bytes<type->bytes||bytes>65536)return wdf_invalid1413;
  result->type=type;
  result->bytes=bytes;
 }else if(local.override)return wdf_invalid1413;
 result->cleanup=local.cleanup;
 result->destroy=local.destroy;
 return 0;
}

static int32_t wdf_context_open1413(wdf1413_context *context,const wdf1413_context_spec *spec){
 void *buffer=0;
 if(spec->bytes){
  buffer=calloc8(1,spec->bytes);
  if(!buffer)return (int32_t)0xc000009au;
 }
 context->spec=*spec;
 context->data=buffer;
 return 0;
}

static void wdf_context_close1413(uint64_t handle,wdf1413_context *context){
 if(context->spec.cleanup)((void(MS*)(uint64_t))context->spec.cleanup)(handle);
 if(context->spec.destroy)((void(MS*)(uint64_t))context->spec.destroy)(handle);
 if(context->data)free8(context->data);
 *context=(wdf1413_context){0};
}

static const wdf1413_context *wdf_object_context1413(wdf1413_globals *,uint64_t);

static void *MS wdf_typed_context1413(wdf1413_globals *globals,uint64_t object,
                                       const wdf1413_context_type *type){
 if(!object||!type||!wdf_globals_live1413(globals))return 0;
 const wdf1413_context *context=0;
 if(object==wdf1413.device_handle)context=&wdf1413.device_context;
 if(object==wdf1413.file.request&&wdf1413.file.owner==tid142())context=&wdf1413.request_context;
 if(!context)context=wdf_object_context1413(globals,object);
 return context&&context->spec.type==type?context->data:0;
}

static void MS wdf_set_request_attributes1413(wdf1413_globals *globals,uint64_t init,
                                              const wdf1413_object_attributes *attributes){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||!wdf1413.adding||
    !init||init!=wdf1413.init_handle)return;
 wdf1413.request_error=attributes?wdf_parse_attributes1413(attributes,&wdf1413.request_spec):wdf_invalid1413;
}

static void MS wdf_set_exclusive1413(wdf1413_globals *globals,uint64_t init,uint8_t exclusive){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||!wdf1413.adding||
    !init||init!=wdf1413.init_handle)return;
 wdf1413.exclusive_error=exclusive>1?wdf_invalid1413:0;
 wdf1413.exclusive=exclusive==1;
}
