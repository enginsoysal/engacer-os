/* One synchronous open for the current private USB control request. The
 * framework stores the file handle internally, as required by class 4. */
static void MS wdf_set_file_config1413(wdf1413_globals *globals,uint64_t init,
                                       const wdf1413_file_config *config,const void *attributes){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||!wdf1413.adding||
    !init||init!=wdf1413.init_handle)return;
 wdf1413.file_error=wdf_invalid1413;
 if(!interface_access1413(config,sizeof(*config),1)||config->size!=sizeof(*config))return;
 wdf1413_file_config local=*config;
 if(attributes||local.file_class!=4||(local.forward!=0&&local.forward!=2)){
  wdf1413.file_error=wdf_unsupported1413;
  return;
 }
 if((local.create&&!driver_callback1413(feature_module1413,local.create))||
    (local.cleanup&&!driver_callback1413(feature_module1413,local.cleanup))||
    (local.close&&!driver_callback1413(feature_module1413,local.close)))return;
 wdf1413.file_config=local;
 wdf1413.file_error=0;
}

static unsigned wdf_file_live1413(const wdf1413_globals *globals,uint64_t file){
 return wdf_globals_live1413(globals)&&file&&file==wdf1413.file.handle&&
        wdf1413.file.owner==tid142();
}

static uint64_t MS wdf_file_device1413(wdf1413_globals *globals,uint64_t file){
 return wdf_file_live1413(globals,file)?wdf1413.device_handle:0;
}

static const wdm1413_unicode_string *MS wdf_file_name1413(wdf1413_globals *globals,uint64_t file){
 return wdf_file_live1413(globals,file)?&wdf1413.file.name:0;
}

static uint64_t MS wdf_create_request_file1413(wdf1413_globals *globals,uint64_t request){
 return request&&request==wdf1413.file.request&&(!wdf1413.file.completions||wdf1413.file.request!=wdf1413.file.create_request)&&
        wdf_file_live1413(globals,wdf1413.file.handle)?wdf1413.file.handle:0;
}

static void MS wdf_complete_open_info1413(wdf1413_globals *globals,uint64_t request,
                                           int32_t status,uint64_t information){
 if(!request||request!=wdf1413.file.request||!wdf_file_live1413(globals,wdf1413.file.handle))
  return;
 if(wdf1413.file.completions){
  wdf1413.file.completions=2;
  return;
 }
 wdf1413.file.completions=1;
 wdf1413.file.status=information||status==0x103?(int32_t)0xc000003eu:status;
}

static wdm1413_file_object *MS wdf_file_wdm_object1413(wdf1413_globals *globals,uint64_t file){
 return wdf_file_live1413(globals,file)?wdf1413.file.wdm_object:0;
}

static int32_t wdf_file_open1413(wdm1413_file_object *wdm_object){
 if(!wdf1413.file_config.size)return 0;
 if(wdf1413.file.handle)return wdf1413.exclusive?(int32_t)0xc0000043u:wdf_invalid1413;
 if(!wdf1413.device_handle)return wdf_invalid1413;
 if(wdf_serial1413>UINT64_MAX-2)return (int32_t)0xc000009au;
 wdf1413.file.name=(wdm1413_unicode_string){0};
 wdf1413.file.handle=++wdf_serial1413;
 wdf1413.file.owner=tid142();
 wdf1413.file.wdm_object=wdm_object;
 uintptr_t call=wdf1413.file_config.create;
 if(!call)return 0;
 int32_t status=wdf_context_open1413(&wdf1413.request_context,&wdf1413.request_spec);
 if(status<0){
  memset(&wdf1413.file,0,sizeof(wdf1413.file));
  return status;
 }
 wdf1413.file.create_request=wdf1413.file.request=++wdf_serial1413;
 ((void(MS*)(uint64_t,uint64_t,uint64_t))call)
  (wdf1413.device_handle,wdf1413.file.request,wdf1413.file.handle);
 status=wdf1413.file.completions==1?wdf1413.file.status:(int32_t)0xc000003eu;
 wdf_context_close1413(wdf1413.file.request,&wdf1413.request_context);
 wdf1413.file.request=0;
 if(status<0)memset(&wdf1413.file,0,sizeof(wdf1413.file));
 return status;
}

static void wdf_file_close1413(void){
 uint64_t handle=wdf1413.file.handle;
 if(!handle)return;
 uintptr_t call=wdf1413.file_config.cleanup;
 if(call)((void(MS*)(uint64_t))call)(handle);
 call=wdf1413.file_config.close;
 if(call)((void(MS*)(uint64_t))call)(handle);
 memset(&wdf1413.file,0,sizeof(wdf1413.file));
}
