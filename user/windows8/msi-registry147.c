/* Actual registry effects with immutable before/after ownership and guarded undo. */
#include "msi-registry147.h"
#include "msi_db.h"
#include "msi-text147.h"
#include "msi-condition147.h"
static unsigned reg_call147(unsigned op,w8_registry_request143*q,w8_registry_result143*r){q->result=(uint64_t)(uintptr_t)r;int64_t code=(int64_t)sys8(W8_SYS_REGISTRY143,op,(uint64_t)(uintptr_t)q,0,0,0);return code<0?(unsigned)-code:0;}
static unsigned reg_wide147(const char*s,uint16_t*out,unsigned cap){unsigned n=cap;return msit_outwide147(s,out,&n);}
static unsigned reg_open147(unsigned root,unsigned view,const char*key,unsigned write,uint64_t*out){
 uint16_t wide[256];unsigned code=reg_wide147(key,wide,256);if(code)return code;
 unsigned flags=root==2?(view==32?0x200u:0x100u):0;
 w8_registry_request143 q={.root=UINT64_C(0x80000000)+root,.name=(uint64_t)(uintptr_t)wide,.access=(write?0x2001fu:0x20019u)|flags};w8_registry_result143 r={0};code=reg_call147(write==1?2:1,&q,&r);if(!code)*out=r.handle;return code;
}
static unsigned reg_close147(uint64_t handle){w8_registry_request143 q={.root=handle};return reg_call147(5,&q,0);}
static unsigned reg_query147(unsigned root,unsigned view,const char*key,const char*name,unsigned*type,uint8_t data[2048],unsigned*bytes){
 uint64_t handle=0;unsigned code=reg_open147(root,view,key,0,&handle);if(code)return code;uint16_t wide[256];code=reg_wide147(name,wide,256);
 if(!code){w8_registry_request143 q={.root=handle,.name=(uint64_t)(uintptr_t)wide,.data=(uint64_t)(uintptr_t)data,.bytes=2048};w8_registry_result143 r={0};code=reg_call147(4,&q,&r);if(!code){*type=r.type;*bytes=r.bytes;}}
 unsigned closed=reg_close147(handle);return code?code:closed;
}
static unsigned reg_write147(unsigned root,unsigned view,const char*key,const char*name,unsigned type,const uint8_t*data,unsigned bytes,unsigned remove){
 uint64_t handle=0;unsigned code=reg_open147(root,view,key,remove?2:1,&handle);if(code)return remove&&code==2?0:code;uint16_t wide[256];code=reg_wide147(name,wide,256);
 if(!code){w8_registry_request143 q={.root=handle,.name=(uint64_t)(uintptr_t)wide,.type=type,.data=(uint64_t)(uintptr_t)data,.bytes=bytes};code=reg_call147(remove?6:3,&q,0);if(remove&&code==2)code=0;}
 unsigned closed=reg_close147(handle);return code?code:closed;
}
static unsigned reg_empty_key147(unsigned root,unsigned view,const char*key){
 uint64_t handle=0;unsigned code=reg_open147(root,view,key,0,&handle);if(code)return code==2?0:code;unsigned empty=1;uint16_t name[256];
 for(unsigned op=7;op<=9;op+=2){w8_registry_request143 q={.root=handle,.name_output=(uint64_t)(uintptr_t)name,.name_capacity=256};w8_registry_result143 r={0};unsigned status=reg_call147(op,&q,&r);if(status==0||status==234)empty=0;else if(status!=259){code=status;break;}}
 unsigned closed=reg_close147(handle);if(code||closed)return code?code:closed;if(!empty)return 0;uint16_t wide[256];code=reg_wide147(key,wide,256);if(code)return code;
 w8_registry_request143 q={.root=UINT64_C(0x80000000)+root,.name=(uint64_t)(uintptr_t)wide,.access=root==2?(view==32?0x200u:0x100u):0};code=reg_call147(10,&q,0);return code==2?0:code;
}
static unsigned ascii_reg147(const char*s){for(unsigned i=0;s[i];++i)if((uint8_t)s[i]>=127)return 0;return 1;}
static unsigned component_reg147(const msia_plan147*p,const char*name){for(unsigned i=0;i<p->component_count;++i)if(equal8(p->components[i].id,name))return i;return UINT32_MAX;}
static unsigned destination_reg147(const msia_plan147*p,int authored,unsigned component,const char*key,unsigned*root,unsigned*view,char out[256]){
 if(authored < -1||authored>2||component>=p->component_count||len8(key)>=256||!ascii_reg147(key))return 50;
 unsigned machine=equal8(msip_get147(&p->properties,"ALLUSERS"),"1");*root=authored<=0?(machine?2:1):(unsigned)authored;*view=(p->components[component].attributes&256)?64:32;
 copy8(out,authored==0?"Software\\Classes\\":"",256);if(len8(out)+len8(key)>=256)return 206;append8(out,key,256);
 /* Selected ordinary HKCU software keys share one view. Per-user Classes redirection is deferred. */
 if(*root==1){const char*classes="Software\\Classes";unsigned n=len8(classes);if(len8(out)>=n){char first[17];memcpy(first,out,n);first[n]=0;if(win_tx_equal147(first,classes)&&(!out[n]||out[n]=='\\'))return 50;}*view=64;}
 return win_tx_reg_path147(out,len8(out)+1,0)?0:87;
}
static int hex_reg147(unsigned c){return c>='0'&&c<='9'?(int)(c-'0'):c>='a'&&c<='f'?(int)(c-'a'+10):c>='A'&&c<='F'?(int)(c-'A'+10):-1;}
static unsigned typed_reg147(const char*text,unsigned*type,uint8_t data[2048],unsigned*bytes){
 *type=1;if(text[0]=='#'&&text[1]=='#')++text;
 else if(text[0]=='#'&&text[1]=='x'){unsigned n=len8(text+2);if((n&1)||n>4096)return 87;*type=3;*bytes=n/2;for(unsigned i=0;i<n;i+=2){int a=hex_reg147((uint8_t)text[i+2]),b=hex_reg147((uint8_t)text[i+3]);if(a<0||b<0)return 87;data[i/2]=(uint8_t)(a*16+b);}return 0;}
 else if(text[0]=='#'&&text[1]=='%'){*type=2;text+=2;}
 else if(text[0]=='#'){const char*p=text+1;unsigned negative=*p=='-';if(*p=='-'||*p=='+')++p;if(!*p)return 87;uint64_t number=0;for(unsigned i=0;p[i];++i){if(p[i]<'0'||p[i]>'9'||number>UINT32_MAX/10u)return 87;number=number*10u+(unsigned)(p[i]-'0');if(number>(negative?UINT64_C(2147483648):UINT32_MAX))return 87;}uint32_t value=negative?(uint32_t)(0u-(uint32_t)number):(uint32_t)number;memcpy(data,&value,4);*type=4;*bytes=4;return 0;}
 uint16_t wide[1024];unsigned cap=1024;unsigned code=msit_outwide147(text,wide,&cap);if(code)return code;*bytes=(cap+1)*2;memcpy(data,wide,*bytes);return 0;
}
static unsigned has_key_reg147(const msij147*j,unsigned root,unsigned view,const char*key){for(unsigned at=1024;at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);if(r->type==WIN_TX_KEY147){const win_tx_key147*k=(const void*)(r+1);if(k->root==root&&k->view==view&&win_tx_equal147((const char*)(k+1),key))return 1;}at+=r->bytes;}return 0;}
static unsigned snapshot_keys147(msij147*j,unsigned root,unsigned view,const char*key){
 char prefix[256];copy8(prefix,key,sizeof(prefix));for(unsigned at=0;;++at){if(!prefix[at]||prefix[at]=='\\'){char saved=prefix[at];prefix[at]=0;uint64_t h=0;unsigned code=reg_open147(root,view,prefix,0,&h);if(!code)code=reg_close147(h);else if(code==2){code=0;if(!has_key_reg147(j,root,view,prefix)){uint8_t record[sizeof(win_tx_key147)+256];win_tx_key147*k=(void*)record;*k=(win_tx_key147){root,view,len8(prefix)+1,0};memcpy(k+1,prefix,k->key_bytes);code=msij_append147(j,WIN_TX_KEY147,record,sizeof(*k)+k->key_bytes);}}
  prefix[at]=saved;if(code)return code;if(!saved)break;
 }}
 return 0;
}
static unsigned quota_reg147(const msia_plan147*p,const msij147*j){
 unsigned keys[3]={0},values[3]={0};for(unsigned at=1024;at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);unsigned root=0,view=0,add=0;if(r->type==WIN_TX_KEY147){const win_tx_key147*k=(const void*)(r+1);root=k->root;view=k->view;add=1;}else if(r->type==WIN_TX_REG147){const win_tx_reg147*v=(const void*)(r+1);root=v->root;view=v->view;add=!v->before_exists;}if(add){unsigned slot=root==1?0:view==32?1:2;if(r->type==WIN_TX_KEY147)++keys[slot];else ++values[slot];}at+=r->bytes;}
 unsigned entries=0;for(unsigned i=0;i<3;++i){if(!keys[i]&&!values[i])continue;w8_registry_request143 q={.root=UINT64_C(0x80000000)+(i?2:1),.access=i?(i==1?0x200u:0x100u):0};w8_registry_result143 r={0};unsigned code=reg_call147(11,&q,&r);if(code)return code;if(r.type>r.name_units||r.bytes>r.disposition||keys[i]>r.name_units-r.type||values[i]>r.disposition-r.bytes)return 1450;entries+=keys[i]*2+values[i]+8;}
 msi8_table links=msi8_table_open("Shortcut");unsigned shortcuts=links.rows;if(links.data.data)free8(links.data.data);if(shortcuts>32)return 1816;entries+=p->selected_files+p->directory_count+shortcuts*2+24;return sys8(W8_SYS_INFO,5,0,0,0,0)<entries?1816:0;
}
/* Selected ordinary set/remove variables are journalled in the owner's hive. */
static unsigned env_variable1412(const char *text,unsigned *root,const char **name){
 unsigned flags=0;
 for(;;++text){
  unsigned bit=*text=='='?1:*text=='-'?2:*text=='*'?4:0;
  if(!bit)break;
  if(flags&bit)return 87;
  flags|=bit;
 }
 if((flags&3)!=3||!*text||len8(text)>=256||!ascii_reg147(text)||
    !win_tx_reg_path147(text,len8(text)+1,1))return 50;
 for(const char *c=text;*c;++c)if(*c=='=')return 87;
 *name=text;*root=flags&4?2:1;
 return 0;
}
static unsigned env_value1412(msia_plan147 *p,const char *authored,const uint8_t *before,
                              unsigned prior_type,unsigned prior_bytes,uint16_t out[1024],unsigned *bytes){
 char expression[4097],formatted[4097];
 unsigned length=len8(authored),mode=0;
 if(!length||length>=sizeof(expression))return 50;
 if(length>=4&&!memcmp(authored,"[~];",4)){authored+=4;length-=4;mode=1;}
 else if(length>=4&&!memcmp(authored+length-4,";[~]",4)){length-=4;mode=2;}
 if(!length)return 50;
 memcpy(expression,authored,length);expression[length]=0;
 for(unsigned i=0;i+3<=length;++i)if(!memcmp(expression+i,"[~]",3))return 50;
 unsigned error=msia_format147(p,expression,formatted,sizeof(formatted));
 if(error)return error;
 if(!formatted[0])return 50;
 if(mode)for(const char *c=formatted;*c;++c)if(*c==';')return 50;
 unsigned units=1024;
 error=msit_outwide147(formatted,out,&units);
 if(error)return error;
 unsigned kept=0;
 if(mode&&prior_bytes){
  if(prior_type!=1||prior_bytes<2||(prior_bytes&1)||before[prior_bytes-2]||before[prior_bytes-1])return 50;
  kept=prior_bytes/2-1;
 }
 if(kept){
  if(units+kept+2>1024)return 1816;
  if(mode==1){memmove(out+kept+1,out,(units+1)*2);memcpy(out,before,kept*2);out[kept]=';';}
  else{out[units]=';';memcpy(out+units+1,before,prior_bytes);}
  units+=kept+1;
 }
 *bytes=(units+1)*2;
 return 0;
}
unsigned msireg_environment1412(msia_plan147 *plan,msij147 *journal){
 msi8_table table=msi8_table_open("Environment");
 unsigned status=0;
 if(table.rows&&(table.columns!=4||table.rows>32))status=50;
 uint8_t *record=0;
 if(!status&&table.rows&&journal){record=alloc8(sizeof(win_tx_reg147)+512+4096);if(!record)status=8;}
 unsigned selected=0;
 for(unsigned row=0;!status&&row<table.rows;++row){
  unsigned component=component_reg147(plan,msi8_text(&table,row,3));
  if(component==UINT32_MAX){status=87;break;}
  if(!plan->components[component].selected)continue;
  ++selected;
  unsigned root=0;const char *name=0;
  status=env_variable1412(msi8_text(&table,row,1),&root,&name);
  if(status)break;
  const char *key=root==1?"Environment":"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment";
  uint8_t before[2048];unsigned prior_type=0,prior_bytes=0;
  status=reg_query147(root,64,key,name,&prior_type,before,&prior_bytes);
  unsigned prior_exists=!status;
  if(status==2)status=0;
  if(status)break;
  uint16_t after[1024];unsigned after_bytes=0;
  status=env_value1412(plan,msi8_text(&table,row,2),before,prior_type,prior_bytes,after,&after_bytes);
  if(status||!journal)continue;
  status=snapshot_keys147(journal,root,64,key);
  if(status)break;
  win_tx_reg147 *value=(void *)record;
  *value=(win_tx_reg147){.root=root,.view=64,.after_type=1,.before_type=prior_type,
       .after_bytes=after_bytes,.before_bytes=prior_bytes,.key_bytes=len8(key)+1,
       .name_bytes=len8(name)+1,.before_exists=prior_exists,.reserved=WIN_TX_ENVIRONMENT1412};
  uint8_t *data=(void *)(value+1);
  memcpy(data,key,value->key_bytes);data+=value->key_bytes;
  memcpy(data,name,value->name_bytes);data+=value->name_bytes;
  memcpy(data,after,after_bytes);data+=after_bytes;
  if(prior_bytes)memcpy(data,before,prior_bytes);
  status=msij_append147(journal,WIN_TX_REG147,record,sizeof(*value)+value->key_bytes+
                        value->name_bytes+after_bytes+prior_bytes);
 }
 if(selected&&!status){
  unsigned write=0,remove=0;
  for(unsigned i=0;i<plan->action_count;++i){
   const msia_action147 *action=plan->actions+i;
   if(equal8(action->name,"WriteEnvironmentStrings")){
    int condition=msia_condition147(plan,action->condition);
    write=condition==MSIC_TRUE147||condition==MSIC_NONE147;
   }
   if(equal8(action->name,"RemoveEnvironmentStrings"))remove=1;
  }
  if(!write||!remove)status=50;
 }
 if(record)free8(record);
 if(table.data.data)free8(table.data.data);
 return status;
}
/* Stage private service records only for operations we can actually perform.
 * A service request must not become a generic registry write on removal. */
static unsigned service_value147(msij147 *j,const char *key,const char *name,const char *text,unsigned number){
 uint8_t bytes[sizeof(win_tx_reg147)+512+2048];
 win_tx_reg147 *v=(void*)bytes;
 *v=(win_tx_reg147){.root=1,.view=64,.reserved=WIN_TX_SERVICE147,
                    .key_bytes=len8(key)+1,.name_bytes=len8(name)+1,.after_type=text?1:4};
 uint8_t *value=bytes+sizeof(*v)+v->key_bytes+v->name_bytes;
 memcpy(v+1,key,v->key_bytes);
 memcpy((char*)(v+1)+v->key_bytes,name,v->name_bytes);
 if(text){
  uint16_t wide[1024];unsigned units=1024;
  unsigned status=msit_outwide147(text,wide,&units);
  if(status)return status;
  v->after_bytes=(units+1)*2;
  memcpy(value,wide,v->after_bytes);
 }else{v->after_bytes=4;memcpy(value,&number,4);}
 return msij_append147(j,WIN_TX_REG147,bytes,sizeof(*v)+v->key_bytes+v->name_bytes+v->after_bytes);
}
static unsigned service_rows147(msia_plan147 *p,msij147 *j,msi8_table *t,msi8_table *ctl){
 if(t->columns!=13||t->rows!=1||ctl->columns!=6||ctl->rows!=1)return 50;
 unsigned c=component_reg147(p,msi8_text(t,0,11));
 if(c>=p->component_count||!p->components[c].selected||
    !equal8(msi8_text(ctl,0,5),p->components[c].id))return 87;
 unsigned f=0;
 while(f<p->file_count&&(p->files[f].component!=c||!equal8(p->files[f].id,p->components[c].key)))f++;
 if(f==p->file_count||!p->files[f].selected)return 87;
 char name[128],other[128],display[256],description[512],image[256],reference[128]="[#";
 if(len8(p->files[f].id)>120)return 206;
 append8(reference,p->files[f].id,sizeof(reference));append8(reference,"]",sizeof(reference));
 if(msia_format147(p,reference,image,sizeof(image))||!image[0]||
    msia_format147(p,msi8_text(t,0,1),name,sizeof(name))||
    msia_format147(p,msi8_text(ctl,0,1),other,sizeof(other))||
    msia_format147(p,msi8_text(t,0,2),display,sizeof(display))||
    msia_format147(p,msi8_text(t,0,12),description,sizeof(description)))return 87;
 if(!msia_leaf147(name,len8(name))||!equal8(other,name)||!ascii_reg147(name))return 87;
 unsigned start=msi8_integer(t,0,4),events=msi8_integer(ctl,0,2);
 if(msi8_integer(t,0,3)!=16||(start!=3&&start!=2)||
    (msi8_integer(t,0,5)&~32768)!=1||(events!=128&&events!=163)||
    *msi8_text(ctl,0,3))return 50;
 if((events==163)!=(p->service_actions==15)||(start==2&&events!=163))return 50;
 if(events==163&&msi8_integer(ctl,0,4)!=1)return 50;
 if(*msi8_text(t,0,6)||*msi8_text(t,0,7)||*msi8_text(t,0,9))return 50;
 const char *account=msi8_text(t,0,8);
 if(*account&&!equal8(account,"LocalSystem"))return 50;
 const char *args=msi8_text(t,0,10);
 unsigned n=len8(args);
 if(n>=3&&n<sizeof(p->service_property)+2&&args[0]=='['&&args[n-1]==']'){
  memcpy(p->service_property,args+1,n-2);p->service_property[n-2]=0;
 }
 char expanded[1024];
 if(msia_format147(p,args,expanded,sizeof(expanded))||
    len8(image)+len8(expanded)+4>sizeof(p->service_command))return 206;
 if(msia_file_path147(p,f,p->service_source))return 87;
 p->service_events=events;
 copy8(p->service_name,name,sizeof(p->service_name));
 copy8(p->service_command,"\"",sizeof(p->service_command));
 append8(p->service_command,image,sizeof(p->service_command));
 append8(p->service_command,expanded[0]?"\" ":"\"",sizeof(p->service_command));
 append8(p->service_command,expanded,sizeof(p->service_command));
 if(!j)return 0;
 char key[256]="System\\CurrentControlSet\\Services\\";
 append8(key,name,sizeof(key));
 uint64_t existing=0;
 unsigned status=reg_open147(1,64,key,0,&existing);
 if(!status){reg_close147(existing);return 1073;}
 if(status!=2)return status;
 status=snapshot_keys147(j,1,64,key);
 if(!status)status=service_value147(j,key,"ImagePath",image,0);
 if(!status)status=service_value147(j,key,"Type",0,16);
 if(!status)status=service_value147(j,key,"Start",0,start);
 if(!status)status=service_value147(j,key,"ErrorControl",0,1);
 if(!status&&expanded[0])status=service_value147(j,key,"Arguments",expanded,0);
 if(!status&&display[0])status=service_value147(j,key,"DisplayName",display,0);
 if(!status&&description[0])status=service_value147(j,key,"Description",description,0);
 return status;
}
unsigned msireg_services147(msia_plan147 *p,msij147 *j){
 if(p->service_actions!=6&&p->service_actions!=15)return 50;
 unsigned stop=0,launch=0;
 unsigned remove=0,files=0,install=0,final=0,del=0,init=0;
 for(unsigned i=0;i<p->action_count;i++){
  msia_action147 *a=p->actions+i;
  if(equal8(a->name,"InstallInitialize"))init=a->sequence;
  if(equal8(a->name,"RemoveFiles"))remove=a->sequence;
  if(equal8(a->name,"InstallFiles"))files=a->sequence;
  if(equal8(a->name,"InstallFinalize"))final=a->sequence;
  if(!a->condition[0]||equal8(a->condition,"VersionNT")){
   if(equal8(a->name,"DeleteServices"))del=a->sequence;
   if(equal8(a->name,"InstallServices"))install=a->sequence;
   if(equal8(a->name,"StopServices"))stop=a->sequence;
   if(equal8(a->name,"StartServices"))launch=a->sequence;
  }
 }
 if(p->service_actions==15&&(stop<=init||stop>=del||launch<=install||launch>=final))return 50;
 if(!init||init>=del||del>=remove||remove>=files||files>=install||install>=final)return 50;
 msi8_table t=msi8_table_open("ServiceInstall"),ctl=msi8_table_open("ServiceControl");
 unsigned status=service_rows147(p,j,&t,&ctl);
 if(t.data.data)free8(t.data.data);
 if(ctl.data.data)free8(ctl.data.data);
 return status;
}
unsigned msireg_control147(msia_plan147 *p,unsigned start){
 if(!(p->service_events&(start?1:job8->command==W8_REMOVE?32:2)))return 0;
 uint16_t name[128];
 if(reg_wide147(p->service_name,name,128))return 87;
 w8_service_status1411 state={0};
 w8_process_result child={0};
 int64_t result;
 if(start){
  w8_process_request request={0};
  copy8(request.source,p->service_source,sizeof(request.source));
  copy8(request.command,p->service_command,sizeof(request.command));
  copy8(request.directory,p->product_root,sizeof(request.directory));
  result=(int64_t)sys8(W8_SYS_PROCESS_CREATE,(uintptr_t)&request,(uintptr_t)&child,(uintptr_t)name,0,0);
  if(result<0)return (unsigned)-result;
  sys8(W8_SYS_PROCESS_CLOSE,child.thread,0,0,0,0);
 }else{
  result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)name,25,(uintptr_t)&state,0,0);
  if(result==-1062)return 0;
  if(result<0)return (unsigned)-result;
 }
 uint64_t began=sys8(W8_SYS_TIME,0,0,0,0,0);
 unsigned error=1053;
 do{
  result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)name,22,(uintptr_t)&state,0,0);
  if(result<0){error=(unsigned)-result;break;}
  if(!start&&state.state==1){error=0;break;}
  if(start){
   result=(int64_t)sys8(W8_SYS_PROCESSES148,child.process,21,0,0,0);
   if(result<0||state.state==1){error=state.exit_code?state.exit_code:1067;break;}
   if(result==1&&state.state==4){error=0;break;}
  }
  sys8(W8_SYS_SLEEP,10,0,0,0,0);
 }while(sys8(W8_SYS_TIME,0,0,0,0,0)-began<120000);
 if(start){
  if(error)sys8(W8_SYS_PROCESS_TERMINATE,child.process,error,0,0,0);
  sys8(W8_SYS_PROCESS_CLOSE,child.process,0,0,0,0);
 }
 return error;
}
unsigned msireg_snapshot147(msia_plan147*p,msij147*j){
 if(!p||!p->costed||!j)return 87;msi8_table table=msi8_table_open("Registry");if(table.rows>128||(table.rows&&table.columns!=6)){if(table.data.data)free8(table.data.data);return 50;}
 uint8_t*record=alloc8(sizeof(win_tx_reg147)+512+4096);if(!record){if(table.data.data)free8(table.data.data);return 8;}unsigned status=0;
 for(unsigned row=0;row<table.rows&&!status;++row){unsigned component=component_reg147(p,msi8_text(&table,row,5));if(component==UINT32_MAX){status=87;break;}if(!p->components[component].selected)continue;
  char key[256],physical[256],name[256],formatted[4097];status=msia_format147(p,msi8_text(&table,row,2),key,sizeof(key));if(!status)status=msia_format147(p,msi8_text(&table,row,3),name,sizeof(name));if(!status)status=msia_format147(p,msi8_text(&table,row,4),formatted,sizeof(formatted));if(status)break;
  if(!ascii_reg147(name)||!win_tx_reg_path147(name,len8(name)+1,1)||equal8(name,"+")||equal8(name,"-")||equal8(name,"*")){status=50;break;}
  unsigned root=0,view=0;status=destination_reg147(p,msi8_integer(&table,row,1),component,key,&root,&view,physical);if(status)break;status=snapshot_keys147(j,root,view,physical);if(status)break;
  win_tx_reg147*v=(void*)record;memset(v,0,sizeof(*v));v->root=root;v->view=view;v->key_bytes=len8(physical)+1;v->name_bytes=len8(name)+1;uint8_t*after=record+sizeof(*v)+v->key_bytes+v->name_bytes;memcpy(v+1,physical,v->key_bytes);memcpy(record+sizeof(*v)+v->key_bytes,name,v->name_bytes);
  status=typed_reg147(formatted,&v->after_type,after,&v->after_bytes);if(status)break;unsigned prior_type=0,prior_bytes=0;status=reg_query147(root,view,physical,name,&prior_type,after+v->after_bytes,&prior_bytes);if(!status){v->before_exists=1;v->before_type=prior_type;v->before_bytes=prior_bytes;}else if(status==2)status=0;if(status)break;
  status=msij_append147(j,WIN_TX_REG147,record,sizeof(*v)+v->key_bytes+v->name_bytes+v->after_bytes+v->before_bytes);
 }
 free8(record);if(table.data.data)free8(table.data.data);if(!status)status=msireg_environment1412(p,j);if(!status&&p->service_actions)status=msireg_services147(p,j);if(!status)status=quota_reg147(p,j);if(!status)status=msij_seal147(j);return status;
}
enum {REG_APPLY147,REG_UNDO147,REG_VERIFY1412};
static unsigned record_reg147(const win_tx_reg147*v,unsigned operation){
 const char*key=(const char*)(v+1),*name=key+v->key_bytes;const uint8_t*after=(const uint8_t*)name+v->name_bytes,*before=after+v->after_bytes;uint8_t actual[2048];unsigned type=0,bytes=0;unsigned code=reg_query147(v->root,v->view,key,name,&type,actual,&bytes);if(code&&code!=2)return code;
 unsigned matches_after=!code&&type==v->after_type&&bytes==v->after_bytes&&!memcmp(actual,after,bytes);
 unsigned matches_before=v->before_exists?!code&&type==v->before_type&&bytes==v->before_bytes&&!memcmp(actual,before,bytes):code==2;
 if(operation==REG_VERIFY1412)return matches_after?0:1018;
 if(operation==REG_UNDO147){if(matches_before||!matches_after)return 0;return reg_write147(v->root,v->view,key,name,v->before_type,before,v->before_bytes,!v->before_exists);}
 if(matches_after)return 0;if(!matches_before)return 1018;return reg_write147(v->root,v->view,key,name,v->after_type,after,v->after_bytes,0);
}
static unsigned registry_effect1412(const win_tx_reg147 *value){
 if(value->reserved==WIN_TX_SERVICE147)return MSIREG_SERVICE147;
 return value->reserved==WIN_TX_ENVIRONMENT1412?MSIREG_ENVIRONMENT1412:MSIREG_VALUES1412;
}
unsigned msireg_effects1412(const msij147 *journal){
 unsigned effects=0;
 for(unsigned at=1024;at<journal->bytes;){
  const win_tx_record147 *record=(const void *)(journal->data+at);
  if(record->type==WIN_TX_REG147)effects|=registry_effect1412((const void *)(record+1));
  at+=record->bytes;
 }
 return effects;
}
unsigned msireg_apply_effects1412(const msij147 *journal,unsigned effects){
 if(!journal||!win_tx_validate147(journal->data,journal->bytes))return 87;
 for(unsigned at=1024;at<journal->bytes;){
  const win_tx_record147 *record=(const void *)(journal->data+at);
  const win_tx_reg147 *value=(const void *)(record+1);
  if(record->type==WIN_TX_REG147&&(registry_effect1412(value)&effects)){
   unsigned status=record_reg147(value,REG_APPLY147);if(status)return status;
  }
  at+=record->bytes;
 }
 return 0;
}
/* A dependency cannot replace an existing value in the selected app. */
unsigned msireg_check_conflicts1412(const msij147 *journal){
 if(!journal||!win_tx_validate147(journal->data,journal->bytes))return 87;
 for(unsigned at=sizeof(win_tx_header147);at<journal->bytes;){
  const win_tx_record147 *record=(const void *)(journal->data+at);
  if(record->type==WIN_TX_REG147){
   const win_tx_reg147 *value=(const void *)(record+1);
   const uint8_t *after=(const uint8_t *)(value+1)+value->key_bytes+value->name_bytes;
   if(value->before_exists&&(value->before_type!=value->after_type||
      value->before_bytes!=value->after_bytes||
      memcmp(after,after+value->after_bytes,value->after_bytes)))return 183;
  }
  at+=record->bytes;
 }
 return 0;
}
unsigned msireg_verify1412(const msij147 *journal){
 if(!journal||!win_tx_validate147(journal->data,journal->bytes))return 87;
 for(unsigned at=sizeof(win_tx_header147);at<journal->bytes;){
  const win_tx_record147 *record=(const void *)(journal->data+at);
  if(record->type==WIN_TX_REG147){
   unsigned status=record_reg147((const void *)(record+1),REG_VERIFY1412);
   if(status)return status;
  }
  at+=record->bytes;
 }
 return 0;
}
unsigned msireg_apply147(const msij147 *journal){return msireg_apply_effects1412(journal,MSIREG_VALUES1412|MSIREG_ENVIRONMENT1412|MSIREG_SERVICE147);}
unsigned msireg_undo_effects1412(const msij147 *journal,unsigned effects,unsigned keys){
 if(!journal||!win_tx_validate147(journal->data,journal->bytes))return 87;
 uint32_t *offsets=alloc8(1024*sizeof(uint32_t));if(!offsets)return 8;
 unsigned count=0,status=0;
 for(unsigned at=1024;at<journal->bytes;){
  offsets[count++]=at;const win_tx_record147 *record=(const void *)(journal->data+at);at+=record->bytes;
 }
 while(count&&!status){
  const win_tx_record147 *record=(const void *)(journal->data+offsets[--count]);
  if(record->type==WIN_TX_REG147){
   const win_tx_reg147 *value=(const void *)(record+1);
   if(registry_effect1412(value)&effects)status=record_reg147(value,REG_UNDO147);
  }else if(keys&&record->type==WIN_TX_KEY147){
   const win_tx_key147 *key=(const void *)(record+1);
   status=reg_empty_key147(key->root,key->view,(const char *)(key+1));
  }
 }
 free8(offsets);return status;
}
unsigned msireg_undo147(const msij147 *journal){return msireg_undo_effects1412(journal,MSIREG_VALUES1412|MSIREG_ENVIRONMENT1412|MSIREG_SERVICE147,1);}
unsigned msireg_appsearch147(msia_plan147*p,unsigned read_registry,unsigned read_directory_properties){
 if(!p||p->costed)return 87;msi8_table search=msi8_table_open("AppSearch"),locator=msi8_table_open("RegLocator"),signatures=msi8_table_open("Signature");unsigned status=0;
 if(search.rows>64||locator.rows>64||(search.rows&&search.columns!=2)||(locator.rows&&locator.columns!=5)||signatures.rows)status=50;
 msi8_table directories={0};
 if(!read_directory_properties)directories=msi8_table_open("Directory");
 if(!read_directory_properties&&(directories.columns!=3))status=50;
 for(unsigned row=0;row<search.rows&&!status;++row){const char*property=msi8_text(&search,row,0),*signature=msi8_text(&search,row,1);unsigned found=0,read_property=read_registry;
  for(unsigned i=0;i<directories.rows;++i)
   if(equal8(property,msi8_text(&directories,i,0)))read_property=0;
  for(unsigned i=0;i<locator.rows&&!status;++i)if(equal8(signature,msi8_text(&locator,i,0))){found=1;int root=msi8_integer(&locator,i,1),kind=msi8_integer(&locator,i,4);if((root!=1&&root!=2)||(kind!=2&&kind!=18)){status=50;break;}char key[256],name[256];status=msia_format147(p,msi8_text(&locator,i,2),key,sizeof(key));if(!status)status=msia_format147(p,msi8_text(&locator,i,3),name,sizeof(name));if(status)break;if(!read_property)continue;
   /* A final property such as an upgrade code can be absent on a clean
    * machine. Never substitute the parent key for an empty child name. */
   const char *authored=msi8_text(&locator,i,2);
   unsigned length=len8(key),raw=len8(authored);
   if(length&&key[length-1]==92&&raw&&authored[raw-1]==']'){
    unsigned start=raw-1;
    while(start&&authored[start]!='[')--start;
    if(start&&authored[start-1]==92&&start==length&&!memcmp(authored,key,length)){
     char namebuf[73];unsigned size=raw-start-2,valid=0;
     if(size&&size<sizeof(namebuf)){
      memcpy(namebuf,authored+start+1,size);namebuf[size]=0;
      if(msip_name147(namebuf,&valid)&&!msip_get147(&p->properties,namebuf)[0])continue;
     }
    }
   }
   uint8_t data[2048];unsigned type=0,bytes=0;status=reg_query147((unsigned)root,kind&16?64:32,key,name,&type,data,&bytes);if(status==2){status=0;continue;}if(status)break;
   char text[4097];if(type==1){if(bytes<2||(bytes&1)||data[bytes-1]||data[bytes-2]){status=13;break;}status=msit_fromwide147((const uint16_t*)(const void*)data,text+1,sizeof(text)-1);if(status)break;if(text[1]=='#')text[0]='#';else memmove(text,text+1,len8(text+1)+1);}
   else if(type==4&&bytes==4){uint32_t n;memcpy(&n,data,4);char reversed[16];unsigned digits=0,at=1;do{reversed[digits++]=(char)('0'+n%10);n/=10;}while(n);text[0]='#';while(digits)text[at++]=reversed[--digits];text[at]=0;}
   else if(type==3){if(bytes>2047){status=1816;break;}text[0]='#';text[1]='x';const char*hex="0123456789ABCDEF";for(unsigned k=0;k<bytes;++k){text[2+k*2]=hex[data[k]>>4];text[3+k*2]=hex[data[k]&15];}text[2+bytes*2]=0;}
   else{status=50;break;}
   status=msip_set147(&p->properties,property,text);
  }
  if(!found)status=50;
 }
 if(search.data.data)free8(search.data.data);if(locator.data.data)free8(locator.data.data);if(signatures.data.data)free8(signatures.data.data);if(directories.data.data)free8(directories.data.data);return status;
}
