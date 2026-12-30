static int com_private_string1411(HANDLE key,const WCHAR *name,WCHAR *out,unsigned capacity){
 unsigned bytes=capacity*sizeof(*out),type=0;
 int error=f_RegQueryValueExW(key,name,0,&type,(void *)out,&bytes);
 if(error)return error;
 if(type!=1||bytes<sizeof(*out)||bytes%sizeof(*out)||bytes>capacity*sizeof(*out))return 13;
 unsigned units=bytes/sizeof(*out);
 for(unsigned i=0;i<units;++i)if(!out[i])return i&&i+1==units?0:13;
 return 13;
}
