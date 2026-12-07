/* USB target capabilities refer to the current native vendor session. */
typedef struct { uint32_t size,contract; } wdf1413_usb_config;

static int32_t wdf_usb_snapshot1413(w8_usb_descriptors1413 *descriptors){
 if(!driver_usb_session1413||
    sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_DESCRIPTORS1413,driver_usb_session1413,
         (uintptr_t)descriptors,sizeof(*descriptors),0))return (int32_t)0xc000009du;
 return 0;
}

static int32_t MS wdf_usb_create1413(wdf1413_globals *globals,uint64_t device,
 const wdf1413_object_attributes *attributes,uint64_t *result){
 if(!wdf_object_scope1413(globals)||!device||device!=wdf1413.device_handle||
    !interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 w8_usb_descriptors1413 descriptors;
 int32_t status=wdf_usb_snapshot1413(&descriptors);
 if(status<0)return status;
 wdf1413_object_attributes owned={.size=sizeof(owned),.execution=1,.synchronization=1};
 if(attributes){
  if(!interface_access1413(attributes,sizeof(*attributes),1))return wdf_invalid1413;
  owned=*attributes;
  if(owned.parent&&owned.parent!=device)return wdf_invalid1413;
 }
 owned.parent=device;
 return wdf_object_make1413(globals,&owned,result,WDF_OBJECT_USB_TARGET1413);
}

static int32_t MS wdf_usb_create_configured1413(wdf1413_globals *globals,uint64_t device,
 const wdf1413_usb_config *config,const wdf1413_object_attributes *attributes,uint64_t *result){
 if(!wdf_object_scope1413(globals)||!interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 if(!interface_access1413(config,sizeof(*config),1)||config->size!=sizeof(*config))return wdf_invalid1413;
 if(config->contract!=0x602)return wdf_unsupported1413;
 return wdf_usb_create1413(globals,device,attributes,result);
}

static int32_t wdf_usb_target_snapshot1413(wdf1413_globals *globals,uint64_t handle,
                                          w8_usb_descriptors1413 *descriptors){
 if(!wdf_object_scope1413(globals))return wdf_invalid1413;
 const wdf_object1413 *target=wdf_object_find1413(handle);
 if(!target||target->closing||target->kind!=WDF_OBJECT_USB_TARGET1413||
    target->parent!=wdf1413.device_handle)return (int32_t)0xc0000008u;
 return wdf_usb_snapshot1413(descriptors);
}

typedef struct {
 uint32_t size,usbdi_version,usb_version,host_capabilities,traits;
} wdf1413_usb_information;
_Static_assert(sizeof(wdf1413_usb_information)==20,"KMDF USB information layout");

static int32_t MS wdf_usb_information1413(wdf1413_globals *globals,uint64_t handle,
                                          wdf1413_usb_information *information){
 if(!interface_access1413(information,sizeof(*information),3)||
    information->size!=sizeof(*information))return wdf_invalid1413;
 w8_usb_descriptors1413 descriptors;
 int32_t status=wdf_usb_target_snapshot1413(globals,handle,&descriptors);
 if(status<0)return status;
 uint8_t attributes=descriptors.configuration[7];
 *information=(wdf1413_usb_information){
  .size=sizeof(*information),
  .usb_version=descriptors.device[2]|(uint32_t)descriptors.device[3]<<8,
  .traits=((attributes&0x40)?1u:0u)|((attributes&0x20)?2u:0u)|(descriptors.high_speed?4u:0u)
 };
 /* The native broker does not advertise a legacy Windows USBDI bus interface. */
 return 0;
}

static void MS wdf_usb_device_descriptor1413(wdf1413_globals *globals,uint64_t handle,uint8_t *output){
 w8_usb_descriptors1413 descriptors;
 if(interface_access1413(output,sizeof(descriptors.device),2)&&
    !wdf_usb_target_snapshot1413(globals,handle,&descriptors))
  memcpy(output,descriptors.device,sizeof(descriptors.device));
}

static int32_t MS wdf_usb_config_descriptor1413(wdf1413_globals *globals,uint64_t handle,
                                                uint8_t *output,uint16_t *length){
 if(!interface_access1413(length,sizeof(*length),3))return wdf_invalid1413;
 w8_usb_descriptors1413 descriptors;
 int32_t status=wdf_usb_target_snapshot1413(globals,handle,&descriptors);
 if(status<0)return status;
 unsigned capacity=*length,required=descriptors.configuration_length;
 *length=descriptors.configuration_length;
 if(!output||capacity<required)return (int32_t)0xc0000023u;
 if(!interface_access1413(output,required,2))return wdf_invalid1413;
 memcpy(output,descriptors.configuration,required);
 return 0;
}

static uint8_t MS wdf_usb_interfaces1413(wdf1413_globals *globals,uint64_t handle){
 w8_usb_descriptors1413 descriptors;
 return wdf_usb_target_snapshot1413(globals,handle,&descriptors)<0?0:descriptors.configuration[4];
}
