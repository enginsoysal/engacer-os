/* Ordered fresh-install effects, published only after complete verification. */
#include "msi-install147.h"
#include "msi-registry147.h"
#include "msi-shortcuts147.h"
#include "msi-condition147.h"
#include "msi_db.h"
#include "msi-actions147.h"

static unsigned verify_installation1412(const msij147 *journal){
 uint64_t before=0,after=0;
 const uint64_t current_thread=UINT64_MAX-1;
 const unsigned query_cycles=14;
 int measured=sys8(W8_SYS_PROCESSES148,current_thread,query_cycles,(uintptr_t)&before,0,0)==0;
 unsigned status=msif_verify147(journal);
 if(!status)status=msireg_verify1412(journal);
 if(measured&&sys8(W8_SYS_PROCESSES148,current_thread,query_cycles,(uintptr_t)&after,0,0)==0&&after>=before){
  print8("MSI verification thread cycles: ");
  number8(after-before);
  print8("\n");
 }
 return status;
}
static unsigned install_path147(char out[256],const char*root,const char*tail){unsigned n=len8(root),m=len8(tail);if(n+m>=256)return 206;memcpy(out,root,n);memcpy(out+n,tail,m+1);return 0;}
static unsigned install_folders1412(msia_plan147 *plan,msij147 *journal){
 msi8_table table=msi8_table_open("CreateFolder");
 unsigned status=0,sequence=0,first=0,last=0;
 for(unsigned i=0;i<plan->action_count;++i){
  const msia_action147 *action=plan->actions+i;
  if(equal8(action->name,"InstallInitialize"))first=action->sequence;
  if(equal8(action->name,"InstallFinalize"))last=action->sequence;
  if(!equal8(action->name,"CreateFolders"))continue;
  int condition=msia_condition147(plan,action->condition);
  if(condition==MSIC_TRUE147||condition==MSIC_NONE147)
   sequence=action->sequence;
 }
 if(table.rows&&(table.columns!=2||table.rows>128))status=50;
 for(unsigned i=0;i<table.rows&&!status;++i){
  const char *component=msi8_text(&table,i,1),*directory=msi8_text(&table,i,0);
  unsigned c=0,d=0;
  while(c<plan->component_count&&!equal8(plan->components[c].id,component))++c;
  while(d<plan->directory_count&&!equal8(plan->directories[d].id,directory))++d;
  if(c==plan->component_count||d==plan->directory_count){status=87;break;}
  if(!plan->components[c].selected)continue;
  const char *relative=plan->directories[d].relative;
  if(sequence<=first||sequence>=last||!plan->directories[d].inside){status=50;break;}
  if(!relative[0])continue;
  unsigned first_bytes=0;
  while(relative[first_bytes]&&relative[first_bytes]!='/')++first_bytes;
  char first_segment[256];
  memcpy(first_segment,relative,first_bytes);first_segment[first_bytes]=0;
  if(win_tx_equal147(first_segment,".Engacer")||win_tx_equal147(first_segment,".EngacerMSI")||
     win_tx_equal147(first_segment,"product.bin")||win_tx_equal147(first_segment,"PrivateShortcuts")){
   status=50;break;
  }
  char full[256],tail[257];
  tail[0]='/';copy8(tail+1,relative,256);
  if(!win_tx_relative147(relative,'/')||install_path147(full,plan->product_root,tail)){status=50;break;}
  for(unsigned k=0;k<plan->file_count&&!status;++k)if(plan->files[k].selected){
   char file[256];status=msia_file_path147(plan,k,file);
   unsigned n=status?0:len8(file);
   if(!status&&len8(full)>=n&&!memcmp(full,file,n)&&(!full[n]||full[n]=='/'))status=183;
  }
  if(journal&&!status){
   unsigned found=0;
   for(unsigned at=sizeof(win_tx_header147);at<journal->bytes;){
    const win_tx_record147 *record=(const void*)(journal->data+at);
    const win_tx_file147 *file=(const void*)(record+1);
    if(record->type==WIN_TX_FILE147&&file->flags==WIN_TX_DIRECTORY1412&&win_tx_equal147(file->path,relative))found=1;
    at+=record->bytes;
   }
   if(!found){
    uint8_t hash[32];engine_sha256("",0,hash);
    status=msij_file147(journal,WIN_TX_FILE147,relative,0,hash,WIN_TX_DIRECTORY1412);
   }
  }
 }
 if(table.data.data)free8(table.data.data);
 return status;
}
static unsigned install_shape147(msia_plan147*p){
 if(p->service_actions){unsigned error=msireg_services147(p,0);if(error)return error;}
 /* An authored false condition means no body is scheduled. Continue never
  * authorizes skipping a body whose condition actually selects execution. */
 if(msip_get147(&p->properties,"Installed")[0]||msip_get147(&p->properties,"REMOVE")[0]||msip_get147(&p->properties,"REINSTALL")[0]||msip_get147(&p->properties,"_EngacerRemove147")[0]||msip_get147(&p->properties,"_EngacerRemoveDone147")[0])return 50;
 unsigned cost=0;for(unsigned i=0;i<p->action_count;++i)if(equal8(p->actions[i].name,"CostFinalize"))cost=p->actions[i].sequence;
 for(unsigned i=0;i<p->action_count;++i){msia_action147*a=p->actions+i;int condition=msia_condition147(p,a->condition);if(condition==MSIC_ERROR147)return 87;
  if(a->kind==MSIA_PROPERTY147){if(a->sequence<=cost)return 50;unsigned captured=p->service_property[0]&&equal8(a->source,p->service_property);for(unsigned k=0;k<p->action_count;++k)if(msia_dll_type147(p->actions[k].kind)&&equal8(a->source,p->actions[k].name))captured=1;if(!captured)return 50;unsigned status=msia_property_action147(p,i);if(status)return status;}
  else if(a->kind&&a->kind!=MSIA_USER_EXE19&&!msia_dll_type147(a->kind)&&condition!=MSIC_FALSE147)return 50;
 }
 static const char*const required[]={"InstallInitialize","InstallFiles","InstallFinalize"};
 unsigned order=0;for(unsigned k=0;k<3;++k){unsigned found=0;for(unsigned i=0;i<p->action_count;++i)if(equal8(p->actions[i].name,required[k])){if(p->actions[i].sequence<=order||msia_condition147(p,p->actions[i].condition)==MSIC_FALSE147||msia_condition147(p,p->actions[i].condition)==MSIC_ERROR147)return 87;order=p->actions[i].sequence;found=1;}if(!found)return 50;}
 unsigned first=0,last=0,file_order=0;for(unsigned i=0;i<p->action_count;++i){msia_action147*a=p->actions+i;if(msia_condition147(p,a->condition)==MSIC_ERROR147)return 50;if(equal8(a->name,"InstallInitialize"))first=a->sequence;if(equal8(a->name,"InstallFinalize"))last=a->sequence;if(equal8(a->name,"InstallFiles"))file_order=a->sequence;}
 for(unsigned i=0;i<p->action_count;++i){msia_action147*a=p->actions+i;if(a->kind&&(a->sequence<=cost||a->sequence>=last))return 50;if((equal8(a->name,"CreateShortcuts")||equal8(a->name,"WriteRegistryValues")||equal8(a->name,"WriteEnvironmentStrings"))&&a->sequence<=file_order)return 50;if(equal8(a->name,"CreateShortcuts")||equal8(a->name,"WriteRegistryValues")||equal8(a->name,"WriteEnvironmentStrings")||equal8(a->name,"PublishProduct")||equal8(a->name,"RegisterProduct")){if(a->sequence<=first||a->sequence>=last)return 50;}}
 /* Empty ancillary authoring is supported. Never silently omit requested
  * directory creation, arbitrary RemoveFile patterns or upgrade behavior. */
 msi8_table removal=msi8_table_open("RemoveFile");unsigned status=install_folders1412(p,0);if(removal.rows&&(removal.columns!=5||removal.rows>256))status=50;
 for(unsigned i=0;!status&&i<removal.rows;++i){if(msi8_text(&removal,i,2)[0]||msi8_integer(&removal,i,4)!=2){status=50;break;}unsigned component=0,directory=0;for(unsigned k=0;k<p->component_count;++k)if(equal8(msi8_text(&removal,i,1),p->components[k].id))component=1;for(unsigned k=0;k<p->directory_count;++k)if(equal8(msi8_text(&removal,i,3),p->directories[k].id))directory=1;if(!component||!directory)status=87;}
 if(removal.data.data)free8(removal.data.data);if(!status&&p->properties.count>254)status=1816;if(!status&&(msip_get147(&p->properties,"_EngacerRemove147")[0]||msip_get147(&p->properties,"_EngacerRemoveDone147")[0]))status=50;return status;
}
unsigned msia_admit147(msia_plan147*p){if(!p||!p->costed)return 87;unsigned status=install_shape147(p);if(status)print8("MSI phase failed: install_shape147\n");if(!status)status=msireg_environment1412(p,0);msica147*actions=0;if(!status)status=msica_prepare147(p,&actions);msica_close147(actions);if(!status)for(unsigned i=0;i<p->launch_count;++i)if(msia_condition147(p,p->launches[i].condition)!=MSIC_TRUE147)return 1603;return status;}
static unsigned install_related147(msia_plan147*p){
 char completion[256];if(!win_product_completion147(completion,sizeof(completion),p->product_root))return 87;w8_file_info pending_done;if(!stat8(completion,&pending_done))return 1618;
 const char*base="/Applications/Windows";w8_file_info info;uint64_t cursor=0;const char*upgrade=msip_get147(&p->properties,"UpgradeCode");
 for(;;){int64_t next=(int64_t)sys8(W8_SYS_ENUM,(uint64_t)(uintptr_t)base,(uint64_t)(uintptr_t)&info,cursor,0,0);if(next<0)return 5;if(!next)return 0;if((uint64_t)next<=cursor)return 13;cursor=(uint64_t)next;
  if(info.kind!=2||!win_product_guid147(info.name,1))return 50;char root[256],path[256];if(!win_product_make147(root,sizeof(root),info.name))return 13;
  unsigned status=install_path147(path,root,"/.EngacerMSI/transaction.bin");if(status)return status;w8_file_info pending;if(!stat8(path,&pending))return 1618;
  status=install_path147(path,root,WIN_TX_READY1412);if(status)return status;if(!stat8(path,&pending))return 1618;
  status=install_path147(path,root,"/product.bin");if(status)return status;
  w8_file_info registered;
  int64_t lookup=(int64_t)sys8(W8_SYS_FILE_OP143,0,15,(uintptr_t)path,(uintptr_t)&registered,0);
  /* A bundle without an MSI registration cannot satisfy an MSI upgrade search. */
  if(lookup==-2)continue;
  if(lookup||registered.kind!=1)return 50;
  void*raw=0;unsigned bytes=load8(path,&raw,WIN_TX_LIMIT147);if(!bytes)return 50;
  if(!win_tx_validate147(raw,bytes)){free8(raw);return 50;}const win_tx_header147*h=raw;
  if(!win_tx_bound147(raw,root,h->user,0)){free8(raw);return 13;}
  unsigned conflict=win_tx_equal147(h->code,p->code)?1638:win_tx_equal147(h->alias,p->program_alias)?183:upgrade[0]&&h->upgrade[0]&&win_tx_equal147(h->upgrade,upgrade)?1638:0;
  free8(raw);if(conflict)return conflict;
 }
}
/* Confirm that the durable commit record still matches the verified
 * effects. Leave a failed record in place for recovery and inspection. */
static unsigned publish_install34(const msij147 *expected,const char *ready,const char *product){
 msij147 *saved=msij_read147(ready,job8->product_root,job8->user_root);
 if(!saved)return 1117;
 unsigned changed=saved->bytes!=expected->bytes||memcmp(saved->data,expected->data,expected->bytes);
 msij_close147(saved);
 if(changed)return 1117;
 int64_t result=(int64_t)sys8(W8_SYS_MOVE,(uintptr_t)ready,(uintptr_t)product,2,0,0);
 return result<0?(unsigned)-result:0;
}
unsigned msia_install147(msia_plan147*p){
 if(!p||!p->costed||!p->source_bytes||job8->command!=W8_INSTALL||!equal8(p->product_root,job8->product_root)||memcmp(p->source_sha256,job8->source_sha147,32))return 87;
 char owner[39];const char *component=0;
 unsigned dependency=win_component_owner1412(p->product_root,owner,&component);
 if(dependency&&!equal8(component,p->code))return 87;
 unsigned status=install_shape147(p);if(status)print8("MSI phase failed: install_shape147\n");
 if(!status&&!dependency)status=install_related147(p);
 if(status)return status;
 for(unsigned i=0;i<p->launch_count;++i)if(msia_condition147(p,p->launches[i].condition)!=MSIC_TRUE147)return 1603;
 msica147*actions=0;status=msica_prepare147(p,&actions);if(status)return status;
 msij147*j=msij_create147(p);if(!j){msica_close147(actions);return 8;}msil_plan147*links=0;
 status=msireg_snapshot147(p,j);if(status)print8("MSI phase failed: msireg_snapshot147\n");
 if(!status){status=install_folders1412(p,j);if(status)print8("MSI phase failed: install_folders1412\n");}
 if(!status){status=msil_prepare147(p,j,&links);if(status)print8("MSI phase failed: msil_prepare147\n");}
 if(!status&&dependency)status=msireg_check_conflicts1412(j);
 if(!status){status=msij_properties147(j,&p->properties);if(status)print8("MSI phase failed: msij_properties147\n");}
 if(!status){int64_t alias=(int64_t)sys8(W8_SYS_ALIAS147,(uint64_t)(uintptr_t)p->program_alias,0,0,0,0);if(alias<0)status=(unsigned)-alias;}
 if(!status){status=msif_stage147(p,j);if(status)print8("MSI phase failed: msif_stage147\n");}if(!status)status=msil_stage147(p,links);if(!status)status=msica_records147(actions,p,j);
 char pending[256],ready[256],product[256];if(!status)status=install_path147(pending,p->product_root,"/.EngacerMSI/transaction.bin");if(!status)status=install_path147(ready,p->product_root,WIN_TX_READY1412);if(!status)status=install_path147(product,p->product_root,"/product.bin");
 if(!status&&j->bytes>WIN_TX_LIMIT147-128)status=1816;
 if(!status)status=msij_write147(j,pending);
 if(!status&&win_product_root147(p->product_root)){
  char intent[256];
  status=install_path147(intent,p->product_root,"/.EngacerMSI/staging.bin");
  if(!status&&remove8(intent))status=1117;
 }
 unsigned required_effects=msireg_effects1412(j);
 unsigned files=0,applied_effects=0,shortcuts=0,final=0;
 for(unsigned i=0;!status&&i<p->action_count;++i){msia_action147*a=p->actions+i;int condition=msia_condition147(p,a->condition);if(condition==MSIC_ERROR147){status=87;break;}if(condition==MSIC_FALSE147)continue;
  if(a->kind==MSIA_PROPERTY147){status=msia_property_action147(p,i);}
  else if(a->kind){if(!files)status=50;else{msia_custom_result147 result;status=msica_run147(actions,p,i,&result);}}
  else if(equal8(a->name,"CreateFolders"))status=msif_directories1412(j,1);
  else if(equal8(a->name,"InstallFiles")){status=msif_promote147(p);files=!status;}
  else if(equal8(a->name,"StopServices"))status=msireg_control147(p,0);
  else if(equal8(a->name,"StartServices")){
   if(!(applied_effects&MSIREG_SERVICE147))status=50;
   else{
    progress8(85,"Waiting for the application service to report running.");
    status=msireg_control147(p,1);
    if(status)print8("MSI service did not reach running state. Installation was not published.\n");
   }
  }
  else if(equal8(a->name,"InstallServices")){
   if(!files)status=50;
   else if(required_effects&MSIREG_SERVICE147){
    status=msireg_apply_effects1412(j,MSIREG_SERVICE147);
    if(!status)applied_effects|=MSIREG_SERVICE147;
   }
  }
  else if(equal8(a->name,"CreateShortcuts")){if(!files)status=50;else{status=msil_apply147(p,links);shortcuts=!status;}}
  else if(equal8(a->name,"WriteRegistryValues")||equal8(a->name,"WriteEnvironmentStrings")){
   unsigned effect=equal8(a->name,"WriteRegistryValues")?MSIREG_VALUES1412:MSIREG_ENVIRONMENT1412;
   if(!files)status=50;
   else if(required_effects&effect){status=msireg_apply_effects1412(j,effect);if(!status)applied_effects|=effect;}
  }
  else if(equal8(a->name,"InstallFinalize")){
   const win_tx_header147*h=(const void*)j->data;if(!files||(required_effects&~applied_effects)||(h->links&&!shortcuts)){status=50;break;}
   status=verify_installation1412(j);
   if(!status){
    int64_t result=(int64_t)sys8(W8_SYS_MOVE,(uintptr_t)pending,(uintptr_t)ready,2,0,0);
    if(result<0)status=(unsigned)-result;
   }
   if(!status){
    status=publish_install34(j,ready,product);
    final=!status;
   }
  }
  sys8(W8_SYS_YIELD,0,0,0,0,0);
 }
 if(status&&p->service_events==163&&(applied_effects&MSIREG_SERVICE147))msireg_control147(p,0);
 if(!status&&!final)status=50;msil_close147(links);msij_close147(j);msica_close147(actions);return status;
}
/* The original effects have finished. Resume only their checked publication. */
unsigned msia_finalize_interrupted1412(void){
 char ready[256],product[256],pending[256];w8_file_info info;
 if(install_path147(ready,job8->product_root,WIN_TX_READY1412))return 206;
 if(stat8(ready,&info))return 2;
 if(install_path147(product,job8->product_root,"/product.bin"))return 206;
 if(install_path147(pending,job8->product_root,"/.EngacerMSI/transaction.bin"))return 206;
 if(!stat8(product,&info)||!stat8(pending,&info))return 13;
 msij147 *journal=msij_read147(ready,job8->product_root,job8->user_root);
 if(!journal)return 13;
 const win_tx_header147 *header=(const void *)journal->data;
 unsigned status=header->install_generation?verify_installation1412(journal):13;
 if(!status){
  int64_t result=(int64_t)sys8(W8_SYS_MOVE,(uintptr_t)ready,(uintptr_t)product,2,0,0);
  if(result<0)status=(unsigned)-result;
 }
 msij_close147(journal);
 return status==2?13:status;
}
