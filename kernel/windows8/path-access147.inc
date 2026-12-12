/* Shared native Windows path grants, also compiled by the storage test adapter. */
#ifdef ENGINE_M14
/* Bundle control records are only accessible through kernel brokers. */
static unsigned bundle_control_path1410(const char *path){
 if(!prefix8(path,"/Applications/Windows"))return 0;
 unsigned offset=sizeof(WIN_PRODUCT_BASE147)-1+38;
 if(length8(path)<=offset||path[offset]!='/')return 0;
 return prefix8(path+offset,"/.Engacer");
}
/* Installer journals and saved sources are not application payload. */
static unsigned bundle_installer_path1412(const char *path){
 const unsigned root_length=sizeof(WIN_PRODUCT_BASE147)-1+38;
 if(!prefix8(path,"/Applications/Windows")||length8(path)<=root_length||
    path[root_length]!='/')return 0;
 const char *relative=path+root_length;
 if(prefix8(relative,"/Dependencies")){
  unsigned component=sizeof(WIN_COMPONENT_DIR1412)-1+38;
  if(length8(relative)<=component||relative[component]!='/')return 0;
  relative+=component;
 }
 return prefix8(relative,"/.EngacerMSI")||prefix8(relative,"/product.bin");
}
static unsigned app_temp_enabled1410(void){
 return input8.command==W8_RUN&&!installer_authority147();
}
static unsigned app_data_enabled261207(void){
 return app_temp_enabled1410()&&!setup_scope_active1412();
}
static void app_work_root1411(const char *kind,char *out){
 char principal[33];
 protected_hash143(input8.user_root,principal);
 copy8(out,input8.product_root,256);
 unsigned n=length8(out);
 copy8(out+n,"/.Engacer/",256-n);
 n=length8(out);
 copy8(out+n,kind,256-n);
 n=length8(out);
 copy8(out+n,principal,256-n);
}
static unsigned setup_drive_grant1412(const char *path){
 if(!setup_scope_active1412())return 0;
 char drive[256];setup_stage_root1412(drive);
 unsigned length=length8(drive);
 copy8(drive+length,"/Drive",sizeof(drive)-length);
 return prefix8(path,drive);
}
static unsigned app_work_grant1411(const char *path){
 if(setup_drive_grant1412(path))return 1;
 if(!app_temp_enabled1410()||!prefix8(path,input8.product_root))return 0;
 const char *suffix=path+length8(input8.product_root);
 const char *kind=prefix8(suffix,"/.Engacer/Temp")?"Temp/":
                  prefix8(suffix,"/.Engacer/Assembly")?"Assembly/":
                  app_data_enabled261207()&&prefix8(suffix,"/.Engacer/AppData")?"AppData/":0;
 if(!kind)return 0;
 char directory[256];app_work_root1411(kind,directory);
 return prefix8(path,directory);
}
/* Component maintenance can read sibling framework manifests and journals,
 * never arbitrary sibling payloads or cached installers. */
static unsigned framework_sibling_read1412(const char *path){
 if(input8.command!=W8_INSTALL&&input8.command!=W8_REPAIR1410&&
    input8.command!=W8_UPDATE1410&&input8.command!=W8_REMOVE)return 0;
 char owner[39];
 if(!win_component_owner1412(input8.product_root,owner,0))return 0;
 if(input8.command==W8_REMOVE&&length8(path)>WIN_PRODUCT_ROOT_BYTES147&&
    !memcmp(path,input8.product_root,WIN_PRODUCT_ROOT_BYTES147)&&
    equal8(path+WIN_PRODUCT_ROOT_BYTES147,"/Package/AppxManifest.xml"))return 1;
 const unsigned base=WIN_PRODUCT_ROOT_BYTES147+sizeof(WIN_COMPONENT_DIR1412)-2;
 if(length8(path)<base||memcmp(path,input8.product_root,base))return 0;
 if(!path[base])return 1;
 const unsigned child=base+1+38;
 if(path[base]!='/'||length8(path)<=child)return 0;
 char root[256],sibling[39];
 memcpy(root,path,child);root[child]=0;
 if(!win_component_owner1412(root,sibling,0))return 0;
 return equal8(path+child,"/product.bin")||equal8(path+child,"/Package/AppxManifest.xml");
}
/* Related-product checks need catalog records, never another product's payload. */
static unsigned installer_catalog_read1410(const char*p){
 if(equal8(p,"/Applications/Windows"))return 1;
 if(!prefix8(p,"/Applications/Windows"))return 0;
 const char*code=p+sizeof(WIN_PRODUCT_BASE147)-1;
 if(length8(code)<=38||code[38]!='/')return 0;
 char guid[39];memcpy(guid,code,38);guid[38]=0;
 if(!win_product_guid147(guid,1))return 0;
 const char*record=code+38;
 if(equal8(record,"/.EngacerMSI/transaction.bin")||equal8(record,WIN_TX_READY1412))return 2;
 return equal8(record,"/product.bin");
}
#endif
static unsigned path8(const char*p,unsigned write){
 if(p[0]!='/'||!p[1]||length8(p)>=255)return 0;unsigned component=0;
 for(unsigned i=1;p[i];++i){if((uint8_t)p[i]<32||p[i]=='\\')return 0;if(p[i]=='/'){if(!component)return 0;component=0;}else{if(++component>63)return 0;if(p[i]=='.'&&(p[i+1]=='/'||!p[i+1])&&(i==1||p[i-1]=='/'||(p[i-1]=='.'&&(i==2||p[i-2]=='/'))))return 0;}}
 if(!component)return 0;
#ifdef ENGINE_M14
 if(!write&&(bootstrap_file_grant1412(p)||framework_sibling_read1412(p)))return 1;
 if(bundle_control_path1410(p)){
  if(!write&&setup_scope_active1412()&&!setup_published_scope1412()){
   unsigned source_length=length8(input8.source);
   if(equal8(p,input8.source)||
      (length8(p)==source_length+5&&!memcmp(p,input8.source,source_length)&&equal8(p+source_length,".deps")))return 1;
  }
  if(write&&setup_published_scope1412()&&setup_drive_grant1412(p))return 0;
  return app_work_grant1411(p);
 }
 if(bundle_installer_path1412(p)&&!installer_authority147()&&
    input8.command!=W8_REPAIR1410&&input8.command!=W8_UPDATE1410)return 0;
 if(setup_scope_active1412()&&!setup_published_scope1412())
  return !write&&(equal8(p,input8.source)||prefix8(p,input8.product_root)||
                   prefix8(p,"/System/Windows/Tools")||prefix8(p,"/System/Windows/Installer"));
 if(app_data_enabled261207()&&prefix8(p,input8.user_root)&&
    prefix8(p+length8(input8.user_root),"/AppData"))return 0;
 if(app_temp_enabled1410()&&prefix8(p,input8.user_root)&&
    (prefix8(p+length8(input8.user_root),"/AppData/Temp")||
     prefix8(p+length8(input8.user_root),"/AppData/Local/assembly")||
     equal8(p+length8(input8.user_root),"/AppData/Local/FusionDownloadCacheLockV3.dat")))return 0;
#endif
 if(!write)return prefix8(p,input8.user_root)||prefix8(p,input8.product_root)||equal8(p,input8.source)
#ifdef ENGINE_M14
  ||prefix8(p,"/System/Windows/Installer")||prefix8(p,"/Data/Windows/Common/Programs")
  ||equal8(p,"/System/Windows/Tools/cmd.exe")||equal8(p,"/System/Windows/Tools/xcopy.exe")
  ||(installer_authority147()&&(installer_catalog_read1410(p)||installer_user_grant147(p,0)))
#endif
  ;
#ifdef ENGINE_M14
#ifdef ENGINE_EXE_BROKER148
 if(spaces142[active_space142]->exe_context148)return prefix8(p,input8.product_root)||exe_user_grant148(p,0);
#endif
 if(input8.command==W8_REPAIR1410||input8.command==W8_UPDATE1410){
  unsigned root=length8(input8.product_root);
  return prefix8(p,input8.product_root)&&
         prefix8(p+root,W8_MAINTAIN_STAGE1410);
 }
 if(installer_authority147())return (prefix8(p,input8.product_root)&&(!equal8(p,input8.product_root)||input8.command==W8_INSTALL||input8.command==W8_REMOVE))||installer_user_grant147(p,0);
#else
 if(input8.command==W8_INSTALL||input8.command==W8_REMOVE)return prefix8(p,input8.product_root)&&(!equal8(p,input8.product_root)||input8.command==W8_INSTALL||input8.command==W8_REMOVE);
#endif
 return input8.command==W8_RUN&&prefix8(p,input8.user_root)&&!equal8(p,input8.user_root);
}

/* Related-product checks only stat a foreign pending transaction. */
static unsigned path_content1410(const char*p){
 if(!path8(p,0))return 0;
#ifdef ENGINE_M14
 if(!prefix8(p,input8.product_root)&&installer_catalog_read1410(p)==2)return 0;
#endif
 return 1;
}
