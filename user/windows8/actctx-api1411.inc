static int MS f_QueryActCtxW(unsigned flags,HANDLE context,const void*sub,unsigned info,
                             void*out,size_t capacity,size_t*used){
 unsigned selection=flags&0x7fffffffu;
 unsigned error=87;
 size_t length=0;
 if((selection==0||selection==4||selection==8||selection==16)&&
    !(selection==4&&context)&&!sub&&(!capacity||out)&&
    (!used||!sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)used,sizeof(*used),2,0,0))){
  if(used)*used=0;
  error=pe8_empty_activation_context(context,selection);
  if(!error){
   switch(info){
    case 1:length=16;break;
    case 2:length=64;break;
    case 5:length=12;break;
    case 6:return 1;
    default:error=87;break;
   }
   if(!error){
    if(capacity<length){if(used)*used=(info==2?0:length);error=122;}
    else if(sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,length,2,0,0))error=998;
    else{memset(out,0,length);if(used)*used=length;return 1;}
   }
  }
 }
 last8(error);return 0;
}
