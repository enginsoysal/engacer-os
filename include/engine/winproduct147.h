#ifndef ENGINE_WINPRODUCT147_H
#define ENGINE_WINPRODUCT147_H
/* A Windows product grant names exactly one canonical GUID directory. */
/* File-backed MSI uses 32-bit package offsets. Buffered formats retain their own bound. */
#define WIN_MSI_FILE_MAX147 0xffffffffu
#define WIN_MSI_SOURCE_MAX1412 (16u*1024u*1024u)
#define WIN_PRODUCT_BASE147 "/Applications/Windows/"
static inline int win_product_guid147(const char*s,unsigned canonical){
 if(!s)return 0;unsigned n=0;while(n<=38&&s[n])++n;if(n!=38||s[0]!='{'||s[37]!='}')return 0;
 for(unsigned i=1;i<37;++i){unsigned c=(unsigned char)s[i];if(i==9||i==14||i==19||i==24){if(c!='-')return 0;}else if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')||(!canonical&&c>='a'&&c<='f')))return 0;}return 1;
}
static inline int win_product_root147(const char*s){if(!s)return 0;const char*base=WIN_PRODUCT_BASE147;unsigned n=0;for(;base[n];++n)if(s[n]!=base[n])return 0;return win_product_guid147(s+n,1);}
static inline int win_product_make147(char*out,unsigned capacity,const char*code){if(!out||!capacity)return 0;out[0]=0;if(capacity<sizeof(WIN_PRODUCT_BASE147)+38||!win_product_guid147(code,0))return 0;unsigned at=0;const char*base=WIN_PRODUCT_BASE147;for(;base[at];++at)out[at]=base[at];for(unsigned i=0;i<=38;++i){char c=code[i];out[at+i]=c>='a'&&c<='f'?c-32:c;}return 1;}
#define WIN_COMPONENT_DIR1412 "/Dependencies/"
#define WIN_PRODUCT_ROOT_BYTES147 ((unsigned)(sizeof(WIN_PRODUCT_BASE147)-1+38))
static inline int win_component_make1412(char *out,unsigned capacity,const char *owner,const char *component){
 const unsigned root=WIN_PRODUCT_ROOT_BYTES147,directory=sizeof(WIN_COMPONENT_DIR1412)-1;
 if(!out||!capacity)return 0;
 out[0]=0;
 if(capacity<=root+directory+38||!win_product_guid147(component,1)||
    !win_product_make147(out,capacity,owner))return 0;
 for(unsigned i=0;i<directory;++i)out[root+i]=WIN_COMPONENT_DIR1412[i];
 for(unsigned i=0;i<=38;++i)out[root+directory+i]=component[i];
 return 1;
}
static inline int win_component_owner1412(const char *path,char owner[39],const char **component){
 if(!path)return 0;
 const unsigned base=sizeof(WIN_PRODUCT_BASE147)-1,root=WIN_PRODUCT_ROOT_BYTES147;
 for(unsigned i=0;i<base;++i)if(path[i]!=WIN_PRODUCT_BASE147[i])return 0;
 for(unsigned i=0;i<38;++i){if(!path[base+i])return 0;owner[i]=path[base+i];}
 owner[38]=0;
 if(!win_product_guid147(owner,1))return 0;
 for(unsigned i=0;i<sizeof(WIN_COMPONENT_DIR1412)-1;++i)if(path[root+i]!=WIN_COMPONENT_DIR1412[i])return 0;
 const char *code=path+root+sizeof(WIN_COMPONENT_DIR1412)-1;
 if(!win_product_guid147(code,1))return 0;
 if(component)*component=code;
 return 1;
}
/* Outside the product root: its last file may disappear before cleanup ends. */
#define WIN_PRODUCT_DONE_BASE147 "/Data/Windows/Transactions/"
static inline int win_product_completion147(char*out,unsigned capacity,const char*root){
 if(out&&capacity)out[0]=0;
 char owner[39];
 if(out&&capacity&&win_component_owner1412(root,owner,0)){
  const unsigned length=WIN_PRODUCT_ROOT_BYTES147+sizeof(WIN_COMPONENT_DIR1412)-1+38;
  if(capacity<length+sizeof(".done"))return 0;
  for(unsigned i=0;i<length;++i)out[i]=root[i];
  for(unsigned i=0;i<sizeof(".done");++i)out[length+i]=".done"[i];
  return 1;
 }
 if(!out||!win_product_root147(root)||capacity<sizeof(WIN_PRODUCT_DONE_BASE147)+38+5)return 0;
 const char*base=WIN_PRODUCT_DONE_BASE147,*code=root+sizeof(WIN_PRODUCT_BASE147)-1,*tail=".done";unsigned at=0;for(unsigned i=0;base[i];++i)out[at++]=base[i];for(unsigned i=0;i<38;++i)out[at++]=code[i];for(unsigned i=0;tail[i];++i)out[at++]=tail[i];out[at]=0;return 1;
}
#endif
