static unsigned patch_source1412(const char *source){
 if(!source)return 0;
 unsigned length=length8(source);
 if(length<4)return 0;
 const char *suffix=source+length-4;
 return suffix[0]=='.'&&(suffix[1]|32)=='m'&&(suffix[2]|32)=='s'&&(suffix[3]|32)=='p';
}
