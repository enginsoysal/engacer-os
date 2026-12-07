/* The native vendor profile selects configuration zero and alternate zero
 * during enumeration. A WDF selection publishes only the pipes xHCI armed. */
typedef struct {
 uint32_t size,type;
 union {
  struct { uint8_t count; uint64_t interface; } single;
  struct { uint8_t requested; const void *pairs; uint8_t configured; } multiple;
 } modes;
} wdf1413_usb_select;
typedef struct {
 uint32_t size,packet;
 uint8_t endpoint,interval,setting;
 uint32_t type,maximum;
} wdf1413_usb_pipe_info;
_Static_assert(sizeof(wdf1413_usb_select)==32&&sizeof(wdf1413_usb_pipe_info)==20,"KMDF USB layouts");

static wdf_object1413 *wdf_usb_object1413(wdf1413_globals *globals,uint64_t handle,unsigned kind){
 if(!wdf_object_scope1413(globals))return 0;
 wdf_object1413 *object=wdf_object_find1413(handle);
 return object&&!object->closing&&object->kind==kind?object:0;
}

static int32_t wdf_usb_active_descriptors1413(const w8_usb_descriptors1413 *descriptors,
 const w8_usb_bulk_pipes1413 *pipes,const uint8_t **interface,const uint8_t **endpoints){
 unsigned length=descriptors->configuration_length,count=0;
 if(length<9||length>sizeof(descriptors->configuration)||descriptors->configuration[4]!=1)
  return wdf_unsupported1413;
 for(unsigned offset=9;offset<length;){
  const uint8_t *entry=descriptors->configuration+offset;
  unsigned size=usb_descriptor_length(entry,length-offset);
  if(!size)return wdf_invalid1413;
  if(entry[1]==4){
   if(size<9||*interface||entry[3]||entry[4]!=2)return wdf_unsupported1413;
   *interface=entry;
  }else if(entry[1]==5){
   if(size<7||!*interface||count>=2||(entry[3]&3)!=2)return wdf_unsupported1413;
   endpoints[count++]=entry;
  }
  offset+=size;
 }
 if(count!=2||!pipes->input||!pipes->output||
    !((endpoints[0][2]==pipes->input&&endpoints[1][2]==pipes->output)||
      (endpoints[1][2]==pipes->input&&endpoints[0][2]==pipes->output)))return wdf_unsupported1413;
 return 0;
}

static int32_t MS wdf_usb_select1413(wdf1413_globals *globals,uint64_t handle,
 const wdf1413_object_attributes *attributes,wdf1413_usb_select *params){
 if(!interface_access1413(params,sizeof(*params),3)||params->size!=sizeof(*params))return wdf_invalid1413;
 unsigned single=params->type==2;
 if(params->type!=2&&params->type!=3)return wdf_unsupported1413;
 if(!single&&(params->modes.multiple.requested||params->modes.multiple.pairs))return wdf_invalid1413;
 wdf1413_object_attributes owned={.size=sizeof(owned),.execution=1,.synchronization=1};
 if(attributes){
  if(!interface_access1413(attributes,sizeof(*attributes),1))return wdf_invalid1413;
  owned=*attributes;
  if(owned.parent)return wdf_invalid1413;
 }
 w8_usb_descriptors1413 descriptors;
 int32_t status=wdf_usb_target_snapshot1413(globals,handle,&descriptors);
 if(status<0)return status;
 w8_usb_bulk_pipes1413 pipes;
 int64_t result=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_BULK_PIPES1413,
                              driver_usb_session1413,(uintptr_t)&pipes,sizeof(pipes),0);
 if(result)return result==-6?(int32_t)0xc000009du:wdf_unsupported1413;
 const uint8_t *interface=0,*endpoints[2];
 status=wdf_usb_active_descriptors1413(&descriptors,&pipes,&interface,endpoints);
 if(status<0)return status;
 wdf1413_object_attributes child={.size=sizeof(child),.execution=1,.synchronization=1,.parent=handle};
 uint64_t new_interface=0;
 status=wdf_object_make1413(globals,&child,&new_interface,WDF_OBJECT_USB_INTERFACE1413);
 if(status<0)return status;
 wdf_object1413 *object=wdf_object_find1413(new_interface);
 memcpy(object->usb.descriptor,interface,sizeof(object->usb.descriptor));
 owned.parent=new_interface;
 for(unsigned i=0;i<2;++i){
  uint64_t pipe=0;
  status=wdf_object_make1413(globals,&owned,&pipe,WDF_OBJECT_USB_PIPE1413);
  if(status<0){wdf_object_retire1413(object);return status;}
  wdf_object1413 *opened=wdf_object_find1413(pipe);
  memcpy(opened->usb.descriptor,endpoints[i],7);
  object->usb.children[i]=pipe;
 }
 wdf_object1413 *target=wdf_object_find1413(handle);
 uint64_t old=target->usb.children[0];
 target->usb.children[0]=new_interface;
 if(single){
  params->modes.single.count=2;
  params->modes.single.interface=new_interface;
 }else params->modes.multiple.configured=1;
 wdf_object_delete1413(globals,old);
 return 0;
}

static uint64_t MS wdf_usb_get_interface1413(wdf1413_globals *globals,uint64_t handle,uint8_t index){
 const wdf_object1413 *target=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_TARGET1413);
 if(!target||index)return 0;
 uint64_t interface=target->usb.children[0];
 return wdf_usb_object1413(globals,interface,WDF_OBJECT_USB_INTERFACE1413)?interface:0;
}

static uint8_t MS wdf_usb_interface_number1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_INTERFACE1413);
 return object?object->usb.descriptor[2]:0;
}

static uint8_t MS wdf_usb_setting_count1413(wdf1413_globals *globals,uint64_t handle){
 return !!wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_INTERFACE1413);
}

static uint8_t MS wdf_usb_setting1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_INTERFACE1413);
 return object?object->usb.descriptor[3]:0;
}

static uint8_t MS wdf_usb_pipe_count1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_INTERFACE1413);
 if(!object)return 0;
 return (uint8_t)(!!wdf_usb_object1413(globals,object->usb.children[0],WDF_OBJECT_USB_PIPE1413)+
                  !!wdf_usb_object1413(globals,object->usb.children[1],WDF_OBJECT_USB_PIPE1413));
}

static uint8_t MS wdf_usb_interface_endpoints1413(wdf1413_globals *globals,uint64_t handle,uint8_t setting){
 const wdf_object1413 *object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_INTERFACE1413);
 return object&&!setting?object->usb.descriptor[4]:0;
}

static void MS wdf_usb_interface_descriptor1413(wdf1413_globals *globals,uint64_t handle,
                                                uint8_t setting,uint8_t *output){
 const wdf_object1413 *object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_INTERFACE1413);
 if(object&&!setting&&interface_access1413(output,sizeof(object->usb.descriptor),2))
  memcpy(output,object->usb.descriptor,sizeof(object->usb.descriptor));
}

static void MS wdf_usb_pipe_info1413(wdf1413_globals *globals,uint64_t handle,wdf1413_usb_pipe_info *info){
 const wdf_object1413 *pipe=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_PIPE1413);
 if(!pipe||!interface_access1413(info,sizeof(*info),3)||info->size!=sizeof(*info))return;
 const uint8_t *descriptor=pipe->usb.descriptor;
 *info=(wdf1413_usb_pipe_info){.size=sizeof(*info),.packet=(descriptor[4]|descriptor[5]<<8)&0x7ff,
  .endpoint=descriptor[2],.interval=descriptor[6],.type=3};
}

static uint64_t MS wdf_usb_get_pipe1413(wdf1413_globals *globals,uint64_t handle,
                                       uint8_t index,wdf1413_usb_pipe_info *info){
 const wdf_object1413 *object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_INTERFACE1413);
 if(!object||index>=2)return 0;
 uint64_t pipe=object->usb.children[index];
 if(!wdf_usb_object1413(globals,pipe,WDF_OBJECT_USB_PIPE1413))return 0;
 if(info)wdf_usb_pipe_info1413(globals,pipe,info);
 return pipe;
}

static uint8_t MS wdf_usb_pipe_in1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *pipe=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_PIPE1413);
 return pipe&&!!(pipe->usb.descriptor[2]&0x80);
}

static uint8_t MS wdf_usb_pipe_out1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *pipe=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_PIPE1413);
 return pipe&&!(pipe->usb.descriptor[2]&0x80);
}
