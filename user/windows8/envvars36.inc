/* Per-process UTF-16 block, shared with the ANSI and child-launch paths.
 * The bridge copies and validates the whole block while running in the
 * calling process. Only this process lock protects read-modify-write. */
#define ENV_CAP36 8192u
static global_mutex36 env_lock36;
static unsigned env_length36(const u16 *s,unsigned cap,unsigned *n){
 if(!s)return 87;
 for(unsigned i=0;i<cap;i++){
  unsigned c=s[i];
  if(!c){*n=i;return 0;}
  if(c>=0xd800&&c<=0xdbff){
   if(++i==cap)return 206;
   if(s[i]<0xdc00||s[i]>0xdfff)return 1113;
  }else if(c>=0xdc00&&c<=0xdfff)return 1113;
 }
 return 206;
}
static unsigned env_key36(const u16 *name,unsigned *n){
 unsigned e=env_length36(name,256,n);if(e)return e;
 if(!*n)return 87;
 for(unsigned i=0;i<*n;i++)if(name[i]=='=')return 87;
 return 0;
}
static unsigned env_find36(const u16 *block,unsigned size,const u16 *key,unsigned n,
                           unsigned *pos,unsigned *end,unsigned *value){
 unsigned i=0;
 while(i<size&&block[i]){
  unsigned start=i;
  while(i<size&&block[i]&&block[i]!='=')i++;
  if(i>=size||block[i]!='=')return 87;
  unsigned v=++i;
  while(i<size&&block[i])i++;
  if(i==size)return 87;
  i++;
  if(v-start!=n+1)continue;
  const u16 *a=block+start,*b=key;
  while(a<block+v-1&&b<key+n){
   unsigned x=next_fold36(&a),y=next_fold36(&b);
   if(x!=y)break;
   if(a==block+v-1&&b==key+n){*pos=start;*end=i;*value=v;return 0;}
  }
 }
 *pos=*end=i;
 return 203;
}
static unsigned env_snapshot36(u16 *block){
 unsigned size=bridge.environment(block,0);
 return size&&size<=ENV_CAP36?size:0;
}
static int WINAPI env_set36(const u16 *name,const u16 *value){
 unsigned nn=0,vn=0,error=env_key36(name,&nn);
 if(!error&&value)error=env_length36(value,2048,&vn);
 if(error)return fail(error);
 u16 *block=global_alloc36(ENV_CAP36*2);if(!block)return fail(8);
 global_enter36(&env_lock36);
 unsigned size=env_snapshot36(block),pos=0,end=0,v=0;
 error=size?env_find36(block,size,name,nn,&pos,&end,&v):bridge.last();
 if(error==203&&!value)error=0;
 else if(!error||error==203){
  unsigned add=value?nn+vn+2:0,used=block[0]?size:1;
  if(used-(end-pos)+add>ENV_CAP36)error=8;
  else{
   if(pos+add>end)for(unsigned i=used;i>end;i--)block[i-1-end+pos+add]=block[i-1];
   else for(unsigned i=end;i<used;i++)block[i-end+pos+add]=block[i];
   if(value){
    for(unsigned i=0;i<nn;i++)block[pos+i]=name[i];
    block[pos+nn]='=';
    for(unsigned i=0;i<=vn;i++)block[pos+nn+1+i]=value[i];
   }
   unsigned next=used-(end-pos)+add;
   if(next==1){block[1]=0;next=2;}
   error=bridge.environment(block,next)?0:bridge.last();
  }
 }
 global_leave36(&env_lock36);
 global_release36(block);
 if(error)return fail(error);
 bridge.error(0);return 1;
}
static unsigned WINAPI env_get36(const u16 *name,u16 *out,unsigned capacity){
 unsigned n=0,error=env_key36(name,&n);
 if(error||(capacity&&!out))return fail(error?error:87);
 u16 *block=global_alloc36(ENV_CAP36*2);if(!block)return fail(8);
 unsigned size=env_snapshot36(block),pos=0,end=0,v=0;
 error=size?env_find36(block,size,name,n,&pos,&end,&v):bridge.last();
 unsigned count=end-v;
 if(!error&&capacity>=count)for(unsigned i=0;i<count;i++)out[i]=block[v+i];
 global_release36(block);
 if(error)return fail(error);
 bridge.error(0);
 return capacity>=count?count-1:count;
}
static unsigned WINAPI env_expand36(const u16 *source,u16 *out,unsigned capacity){
 unsigned length=0,error=env_length36(source,ENV_CAP36,&length);
 if(error||(capacity&&!out))return fail(error?error:87);
 u16 *block=global_alloc36(ENV_CAP36*4);if(!block)return fail(8);
 u16 *result=block+ENV_CAP36;
 unsigned size=env_snapshot36(block),used=0;
 if(!size)error=bridge.last();
 for(unsigned i=0;i<length&&!error;){
  const u16 *part=source+i;unsigned take=1,advance=1;
  if(source[i]=='%'){
   unsigned j=i+1;while(j<length&&source[j]!='%')j++;
   if(j<length&&j>i+1){
    unsigned pos=0,end=0,v=0;
    if(j-i-1>255){error=206;break;}
    unsigned rc=env_find36(block,size,part+1,j-i-1,&pos,&end,&v);
    advance=j-i+1;
    if(rc==203)take=advance;
    else if(rc){error=rc;break;}
    else{part=block+v;take=end-v-1;}
   }
  }
  if(take>=ENV_CAP36-used){error=206;break;}
  for(unsigned k=0;k<take;k++)result[used++]=part[k];
  i+=advance;
 }
 if(!error&&capacity>used){for(unsigned i=0;i<used;i++)out[i]=result[i];out[used]=0;}
 global_release36(block);
 return error?fail(error):used+1;
}
#undef ENV_CAP36
