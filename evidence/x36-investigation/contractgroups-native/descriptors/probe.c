#include "prefix.h"
API U OpenProcessToken(H,U,H*);
API U CreateWellKnownSid(U,void*,void*,U*);
API U GetTokenInformation(H,U,void*,U,U*);
API U InitializeAcl(void*,U,U);
API U AddAccessAllowedAce(void*,U,U,void*);
API U InitializeSecurityDescriptor(void*,U);
API U SetSecurityDescriptorDacl(void*,U,void*,U);
API U SetSecurityDescriptorGroup(void*,void*,U);
API U SetSecurityDescriptorOwner(void*,void*,U);
typedef struct {B rev,pad;W ctrl;U padding;void *owner,*group,*sacl,*dacl;} SD;
_Static_assert(sizeof(SD)==40,"SD");
static const B seed[128]={
#include "seed.h"
};
static U kinds[]={
#include "cases.inc"
};
static U buf[1024];
#define DO(i,call) do{SetLastError(0);buf[i]=!!(call);buf[i+1]=buf[i]?0:GetLastError();}while(0)
static B s[47][32];
void entry(void){
 InitCommonControls();
 for(U i=0;i<47;i++){
  U off=18*i,n=0;
  for(U j=0;j<32;j++)s[i][j]=165;
  DO(off,CreateWellKnownSid(kinds[i],0,0,&n));buf[off+2]=n;
  if(n<8||n>16)continue;
  n--;DO(off+3,CreateWellKnownSid(kinds[i],0,s[i],&n));buf[off+5]=n;
  for(U j=0;j<32;j++)if(s[i][j]!=165)buf[off+6]++;
  DO(off+7,CreateWellKnownSid(kinds[i],0,s[i],&n));buf[off+9]=n;
  for(U j=0;j<32;j++)((B*)(buf+off+10))[j]=s[i][j];
 }
 U n=32;
 DO(850,CreateWellKnownSid(9999,0,s[0],&n));DO(852,CreateWellKnownSid(1,0,s[0],0));
 DO(854,CreateWellKnownSid(1,s[0],s[0],&n));
 B acl[64];for(U j=0;j<64;j++)acl[j]=165;
 DO(856,InitializeAcl(acl,7,2));DO(858,InitializeAcl(acl,48,2));
 DO(860,AddAccessAllowedAce(acl,2,seed[0]+256*seed[1],s[1]));
 DO(862,AddAccessAllowedAce(acl,2,seed[2]+256*seed[3],s[2]));
 DO(864,AddAccessAllowedAce(acl,2,1,s[1]));
 for(U j=0;j<64;j++)((B*)(buf+866))[j]=acl[j];
 SD sd;
 DO(882,InitializeSecurityDescriptor(&sd,2));
 DO(884,InitializeSecurityDescriptor(&sd,1));
 DO(886,SetSecurityDescriptorOwner(&sd,s[1],1));
 DO(888,SetSecurityDescriptorGroup(&sd,s[2],0));
 DO(890,SetSecurityDescriptorDacl(&sd,1,acl,1));
 buf[892]=sd.rev+256*sd.pad+65536*sd.ctrl;
 buf[893]=sd.owner==s[1];buf[894]=sd.group==s[2];buf[895]=!sd.sacl;buf[896]=sd.dacl==acl;
 B invalid[16]={2,1};
 DO(898,SetSecurityDescriptorGroup(&sd,invalid,1));buf[900]=sd.group==s[2];buf[901]=sd.ctrl;
 sd.rev=0;DO(902,SetSecurityDescriptorOwner(&sd,0,0));buf[904]=sd.owner==s[1];
 H tok=0;B user[64];
 for(U j=0;j<64;j++)user[j]=165;
 DO(906,OpenProcessToken((H)-1,8,&tok));
 n=0;DO(908,GetTokenInformation(tok,1,0,0,&n));buf[910]=n;
 DO(911,GetTokenInformation(tok,1,user,43,&n));buf[913]=n;
 for(U j=0;j<64;j++)if(user[j]!=165)buf[914]++;
 DO(915,GetTokenInformation(tok,1,user,44,&n));buf[917]=n;
 buf[918]=*(H*)(void*)user==(H)(user+16);
 for(U j=8;j<64;j++)((B*)(buf+919))[j-8]=user[j];
 DO(934,CloseHandle(tok));DO(936,GetTokenInformation(tok,1,user,64,&n));
 DO(938,GetTokenInformation(0,1,user,64,&n));
 H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);n=0;
 if(!WriteFile(file,buf,sizeof buf,&n,0)||n!=sizeof buf||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
