/* Configuration Manager view of present, app-registered USB interfaces. */
#include <engine/windows/guid.h>
#include <engine/windows/raw_input1413.h>
#include <engine/windows/usb_interface1413.h>

enum { CM_SUCCESS1413=0,CM_INVALID_POINTER1413=3,CM_INVALID_FLAG1413=4,
       CM_BUFFER_SMALL1413=0x1a,CM_FAILURE1413=0x13 };

static void usb_hex_identity1413(WCHAR *out,unsigned digits,unsigned value){
 static const WCHAR hex[]=u"0123456789ABCDEF";
 for(unsigned i=0;i<digits;++i)out[i]=hex[(value>>(4*(digits-i-1)))&15u];
}

static unsigned usb_instance1413(const w8_usb_interface1413 *identity,WCHAR *out){
 static const WCHAR hardware[]=u"USB\\VID_0000&PID_0000\\";
 memcpy(out,hardware,sizeof(hardware));
 usb_hex_identity1413(out+8,4,identity->vendor);
 usb_hex_identity1413(out+17,4,identity->product);
 unsigned units=sizeof(hardware)/sizeof(*hardware)-1;
 if(identity->serial_units>W8_USB_SERIAL_MAX1413)return 0;
 if(identity->serial_units){
  for(unsigned i=0;i<identity->serial_units;++i){
   WCHAR ch=identity->serial[i];
   if(ch<=32||ch=='\\'||ch=='/'||ch=='#')return 0;
   out[units++]=ch;
  }
 }else{
  usb_hex_identity1413(out+units,8,identity->controller_bdf);
  units+=8;
  out[units++]='&';
  usb_hex_identity1413(out+units,8,identity->route);
  units+=8;
  out[units++]='&';
  usb_hex_identity1413(out+units,2,identity->port);
  units+=2;
 }
 out[units]=0;
 return units;
}

static unsigned usb_registry_string1413(HANDLE key,const WCHAR *value,WCHAR *out,unsigned capacity){
 unsigned type=0,bytes=capacity*sizeof(*out);
 if(f_RegQueryValueExW(key,value,0,&type,out,&bytes)||type!=1||
    bytes<2||(bytes&1)||bytes>capacity*sizeof(*out))return 0;
 unsigned units=bytes/2-1;
 if(out[units])return 0;
 for(unsigned i=0;i<units;++i)if(!out[i])return 0;
 return units;
}

static unsigned usb_registry_has_class1413(HANDLE key,const uint8_t *class_id){
 WCHAR list[256];
 unsigned type=0,bytes=sizeof(list);
 int result=f_RegQueryValueExW(key,u"DeviceInterfaceGUIDs",0,&type,list,&bytes);
 if(result==2){
  /* The USB extended-properties descriptor can register a single GUID. */
  unsigned units=usb_registry_string1413(key,u"DeviceInterfaceGUID",list,sizeof(list)/sizeof(*list));
  uint8_t parsed[16];
  return units&&win_guid_parse(list,units,parsed)&&!memcmp(parsed,class_id,sizeof(parsed));
 }
 if(result||type!=7||bytes<4||(bytes&1)||bytes>sizeof(list)||list[bytes/2-1]||list[bytes/2-2])return 0;
 unsigned start=0;
 for(unsigned i=0;i<bytes/2&&list[start];++i)if(!list[i]){
  uint8_t parsed[16];
  if(win_guid_parse(list+start,i-start,parsed)&&!memcmp(parsed,class_id,sizeof(parsed)))return 1;
  start=i+1;
 }
 return 0;
}

static unsigned usb_registry_binding1413(const WCHAR *instance,unsigned units,
                                         const uint8_t *class_id,char path[256]){
 static const WCHAR enum_root[]=u"SYSTEM\\CurrentControlSet\\Enum\\";
 static const WCHAR params[]=u"\\Device Parameters";
 static const WCHAR service_root[]=u"SYSTEM\\CurrentControlSet\\Services\\";
 WCHAR registry_path[256],service[64],image[256];
 unsigned offset=sizeof(enum_root)/sizeof(*enum_root)-1;
 memcpy(registry_path,enum_root,offset*sizeof(*enum_root));
 memcpy(registry_path+offset,instance,(units+1)*sizeof(*instance));
 HANDLE key=0;
 if(f_RegOpenKeyExW(0x80000002u,registry_path,0,1,&key))return 0;
 unsigned service_units=usb_registry_string1413(key,u"Service",service,sizeof(service)/sizeof(*service));
 f_RegCloseKey(key);
 if(!service_units)return 0;
 for(unsigned i=0;i<service_units;++i){
  WCHAR ch=service[i];
  if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch=='_'||ch=='-'))return 0;
 }
 memcpy(registry_path+offset+units,params,sizeof(params));
 if(f_RegOpenKeyExW(0x80000002u,registry_path,0,1,&key))return 0;
 unsigned matches=usb_registry_has_class1413(key,class_id);
 f_RegCloseKey(key);
 if(!matches)return 0;
 offset=sizeof(service_root)/sizeof(*service_root)-1;
 memcpy(registry_path,service_root,offset*sizeof(*service_root));
 memcpy(registry_path+offset,service,(service_units+1)*sizeof(*service));
 if(f_RegOpenKeyExW(0x80000002u,registry_path,0,1,&key))return 0;
 unsigned image_units=usb_registry_string1413(key,u"ImagePath",image,sizeof(image)/sizeof(*image));
 f_RegCloseKey(key);
 return image_units&&nativepath8(image,path);
}

static unsigned usb_interface_list1413(const uint8_t *class_id,const WCHAR *filter,
                                       WCHAR *out,unsigned capacity,unsigned *required,unsigned flags){
 /* PRESENT is zero. The private enumerator has no disconnected inventory. */
 if(flags)return CM_INVALID_FLAG1413;
 if(!class_id||sys8(W8_SYS_ACCESS,(uintptr_t)class_id,16,1,0,0))return CM_INVALID_POINTER1413;
 if(filter){
  for(unsigned i=0;;++i){
   if(i==160||sys8(W8_SYS_ACCESS,(uintptr_t)(filter+i),2,1,0,0))return CM_INVALID_POINTER1413;
   if(!filter[i])break;
  }
 }
 w8_usb_vendor_device1413 devices[RAW1413_SLOTS];
 int64_t count=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_LIST_VENDOR1413,
                            0,(uintptr_t)devices,sizeof(devices),0);
 if(count<0||count>RAW1413_SLOTS)return CM_FAILURE1413;
 WCHAR list[RAW1413_SLOTS*56+1];
 unsigned used=0;
 for(unsigned i=0;i<(unsigned)count;++i){
  WCHAR instance[160];
  char driver[256];
  unsigned units=usb_instance1413(&devices[i].identity,instance);
  if(!units||(filter&&*filter&&(wlen8(filter)!=units||memcmp(filter,instance,units*sizeof(*instance)))))continue;
  if(!usb_registry_binding1413(instance,units,class_id,driver))continue;
  used+=pe8_usb_discovered_link1413(driver,devices[i].device,list+used,56);
 }
 list[used++]=0;
 *required=used;
 if(out){
  if(capacity<used)return CM_BUFFER_SMALL1413;
  if(sys8(W8_SYS_ACCESS,(uintptr_t)out,used*sizeof(*out),2,0,0))return CM_INVALID_POINTER1413;
  memcpy(out,list,used*sizeof(*out));
 }
 return CM_SUCCESS1413;
}

static unsigned MS f_CM_Get_Device_Interface_List_SizeW(unsigned *units,const uint8_t *class_id,
                                                        const WCHAR *filter,unsigned flags){
 if(!units||sys8(W8_SYS_ACCESS,(uintptr_t)units,sizeof(*units),2,0,0))return CM_INVALID_POINTER1413;
 return usb_interface_list1413(class_id,filter,0,0,units,flags);
}

static unsigned MS f_CM_Get_Device_Interface_ListW(const uint8_t *class_id,const WCHAR *filter,
                                                   WCHAR *out,unsigned capacity,unsigned flags){
 unsigned required=0;
 if(!out)return CM_INVALID_POINTER1413;
 return usb_interface_list1413(class_id,filter,out,capacity,&required,flags);
}
