/* KMDF 1.15 plug-and-play callbacks for an app-owned USB interface. The
 * controller owns the IRQ and DMA resources, so the function has empty lists. */
static void MS wdf_set_pnp1413(wdf1413_globals *globals,uint64_t init,
                               const wdf1413_pnp_callbacks *callbacks){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||!wdf1413.adding||
    !init||init!=wdf1413.init_handle)return;
 wdf1413.pnp_error=wdf_invalid1413;
 if(!interface_access1413(callbacks,sizeof(*callbacks),1)||callbacks->size!=sizeof(*callbacks))
  return;
 wdf1413_pnp_callbacks local=*callbacks;
 for(unsigned i=0;i<sizeof(local.callbacks)/sizeof(*local.callbacks);i++)
  if(local.callbacks[i]&&!driver_callback1413(feature_module1413,local.callbacks[i]))return;
 if(local.callbacks[WDF_PNP_POST_INTERRUPTS1413]||local.callbacks[WDF_PNP_PRE_INTERRUPTS1413]||
    local.callbacks[WDF_PNP_RELATIONS1413]||local.callbacks[WDF_PNP_USAGE1413]||
    local.callbacks[WDF_PNP_USAGE_EX1413]){
  wdf1413.pnp_error=wdf_unsupported1413;
  return;
 }
 wdf1413.pnp=local;
 wdf1413.pnp_error=0;
}

static unsigned wdf_resource_list1413(const wdf1413_globals *globals,uint64_t list){
 return wdf_globals_live1413(globals)&&list&&
        (list==wdf1413.raw_resources||list==wdf1413.translated_resources);
}

static unsigned MS wdf_resource_count1413(wdf1413_globals *globals,uint64_t list){
 if(!wdf_resource_list1413(globals,list))fail8("Invalid private WDF resource list.");
 return 0;
}

static const void *MS wdf_resource_descriptor1413(wdf1413_globals *globals,uint64_t list,unsigned index){
 (void)index;
 if(!wdf_resource_list1413(globals,list))fail8("Invalid private WDF resource list.");
 return 0;
}

static int32_t wdf_pnp_start1413(void){
 if(!wdf1413.pnp.size)return 0;
 if(wdf_serial1413>UINT64_MAX-2)return (int32_t)0xc000009au;
 uint64_t session=driver_usb_session1413;
 if(!session||(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_RESUME1413,session,0,0,0))
  return (int32_t)0xc000009du;
 uint64_t device=wdf1413.device_handle;
 wdf1413.raw_resources=++wdf_serial1413;
 wdf1413.translated_resources=++wdf_serial1413;
 /* ReleaseHardware must cover partially prepared devices too. */
 wdf1413.prepared=1;
 const uintptr_t *callbacks=wdf1413.pnp.callbacks;
 uintptr_t call=callbacks[WDF_PNP_PREPARE1413];
 int32_t status=call?((int32_t(MS*)(uint64_t,uint64_t,uint64_t))call)
  (device,wdf1413.raw_resources,wdf1413.translated_resources):0;
 if(status<0)return status;
 call=callbacks[WDF_PNP_D0_ENTRY1413];
 status=call?((int32_t(MS*)(uint64_t,unsigned))call)(device,5):0;
 if(status<0)return status;
 wdf1413.in_d0=1;
 call=callbacks[WDF_PNP_MANAGED_INIT1413];
 if(!call)return 0;
 status=((int32_t(MS*)(uint64_t))call)(device);
 wdf1413.managed=status>=0;
 return status;
}

static void wdf_pnp_stop1413(void){
 if(!wdf1413.prepared)return;
 uint64_t device=wdf1413.device_handle;
 const uintptr_t *callbacks=wdf1413.pnp.callbacks;
 uint64_t current=sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CURRENT1413,0,0,0,0);
 uintptr_t call=callbacks[WDF_PNP_SURPRISE1413];
 if(current!=driver_usb_session1413&&call)((void(MS*)(uint64_t))call)(device);
 call=callbacks[WDF_PNP_MANAGED_SUSPEND1413];
 if(wdf1413.managed&&call)((int32_t(MS*)(uint64_t))call)(device);
 call=callbacks[WDF_PNP_D0_EXIT1413];
 if(wdf1413.in_d0&&call)((int32_t(MS*)(uint64_t,unsigned))call)(device,5);
 call=callbacks[WDF_PNP_RELEASE1413];
 if(call)((int32_t(MS*)(uint64_t,uint64_t))call)(device,wdf1413.translated_resources);
 call=callbacks[WDF_PNP_MANAGED_FLUSH1413];
 if(wdf1413.managed&&call)((void(MS*)(uint64_t))call)(device);
 call=callbacks[WDF_PNP_MANAGED_CLEANUP1413];
 if(wdf1413.managed&&call)((void(MS*)(uint64_t))call)(device);
 wdf1413.prepared=wdf1413.in_d0=wdf1413.managed=0;
 wdf1413.raw_resources=wdf1413.translated_resources=0;
}
