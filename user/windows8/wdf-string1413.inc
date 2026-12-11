static int32_t wdf_string_store1413(wdf_object1413 *object,const WCHAR *text,unsigned bytes){
 WCHAR *copy=alloc8(bytes+sizeof(*copy));
 if(!copy)return (int32_t)0xc000009au;
 if(bytes)memcpy(copy,text,bytes);
 copy[bytes/sizeof(*copy)]=0;
 if(object->string.buffer)free8((void *)(uintptr_t)object->string.buffer);
 object->string=(wdm1413_unicode_string){.length=bytes,.maximum_length=bytes+sizeof(*copy),
                                         .buffer=(uintptr_t)copy};
 return 0;
}

static int32_t MS wdf_string_create1413(wdf1413_globals *globals,const wdm1413_unicode_string *text,
 const wdf1413_object_attributes *attributes,uint64_t *result){
 const WCHAR *data=0;
 unsigned bytes=0;
 if(text){
  if(!interface_access1413(text,sizeof(*text),1)||(text->length&1)||
     text->length>text->maximum_length||text->length>2048)return wdf_invalid1413;
  bytes=text->length;
  data=(const void *)(uintptr_t)text->buffer;
  if(bytes&&!interface_access1413(data,bytes,1))return wdf_invalid1413;
 }
 int32_t status=wdf_object_make1413(globals,attributes,result,WDF_OBJECT_STRING1413);
 if(status<0)return status;
 wdf_object1413 *object=wdf_object_find1413(*result);
 status=wdf_string_store1413(object,data,bytes);
 if(status<0){
  wdf_object_retire1413(object);
  *result=0;
 }
 return status;
}

static void MS wdf_string_get1413(wdf1413_globals *globals,uint64_t handle,wdm1413_unicode_string *result){
 wdf_object1413 *object=wdf_object_find1413(handle);
 if(wdf_object_scope1413(globals)&&object&&object->kind==WDF_OBJECT_STRING1413&&
    interface_access1413(result,sizeof(*result),2))*result=object->string;
}

static int32_t MS wdf_registry_query_string1413(wdf1413_globals *globals,uint64_t key,
 const wdm1413_unicode_string *name,uint64_t handle){
 wdf_object1413 *object=wdf_object_find1413(handle);
 if(!wdf_object_scope1413(globals)||!object||object->closing||object->kind!=WDF_OBJECT_STRING1413)
  return wdf_invalid1413;
 WCHAR text[1024];
 w8_registry_result143 result={0};
 int32_t status=wdf_registry_read1413(globals,key,name,text,sizeof(text),&result);
 if(status<0)return status;
 if(result.type!=1)return (int32_t)0xc0000024u;
 if(result.bytes<2||(result.bytes&1)||result.bytes>sizeof(text))return (int32_t)0xc000003eu;
 unsigned count=result.bytes/sizeof(*text);
 if(text[count-1])return (int32_t)0xc000003eu;
 for(unsigned i=0;i+1<count;i++)if(!text[i])return (int32_t)0xc000003eu;
 return wdf_string_store1413(object,text,result.bytes-2);
}

static int32_t MS wdf_registry_query_multi1413(wdf1413_globals *globals,uint64_t key,
 const wdm1413_unicode_string *name,const wdf1413_object_attributes *attributes,uint64_t handle){
 wdf_object1413 *collection=wdf_collection_live1413(globals,handle);
 if(!collection)return wdf_invalid1413;
 WCHAR text[1024];
 w8_registry_result143 result={0};
 int32_t status=wdf_registry_read1413(globals,key,name,text,sizeof(text),&result);
 if(status<0)return status;
 if(result.type!=7)return (int32_t)0xc0000024u;
 if(!result.bytes)return (int32_t)0xc0000089u;
 if(result.bytes<4||(result.bytes&1)||result.bytes>sizeof(text))return (int32_t)0xc000003eu;
 unsigned end=result.bytes/sizeof(*text)-1;
 if(text[end]||text[end-1])return (int32_t)0xc000003eu;
 if(!text[0])return end==1?(int32_t)0xc0000089u:(int32_t)0xc000003eu;
 unsigned first=collection->count,start=0;
 for(unsigned i=0;i<end;i++){
  if(text[i])continue;
  if(i==start){status=(int32_t)0xc000003eu;break;}
  wdm1413_unicode_string input={.length=(i-start)*2,.maximum_length=(i-start+1)*2,
                               .buffer=(uintptr_t)(text+start)};
  uint64_t item=0;
  status=wdf_string_create1413(globals,&input,attributes,&item);
  if(status<0)break;
  status=wdf_collection_add1413(globals,handle,item);
  if(status<0){wdf_object_delete1413(globals,item);break;}
  start=i+1;
 }
 if(status<0)while(collection->count>first){
  wdf_object_delete1413(globals,collection->items[collection->count-1]);
  wdf_collection_drop1413(collection,collection->count-1);
 }
 return status;
}
