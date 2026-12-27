/* Actual MSI database-derived properties and ordered action admission. */
#include "msi-plan147.h"
#include "msi_db.h"
#include "msi-condition147.h"
#include <engine/sha256.h>
#include <engine/winproduct147.h>
static msia_plan147 *active_plan147;
static unsigned exe_word147(const uint8_t *p){
 return p[0]|((unsigned)p[1]<<8);
}
static uint32_t exe_dword147(const uint8_t *p){
 return exe_word147(p)|((uint32_t)exe_word147(p+2)<<16);
}
/* Identify an EXE header for diagnostics only. A matching machine does not
   establish loadability or grant authority to run the deferred action. */
static const char *exe_header147(msi8_stream_reader *reader){
 uint8_t dos[64],pe[26];
 const char *invalid="invalid EXE header",*unavailable="source unavailable";
 if(reader->bytes<sizeof(dos))return invalid;
 if(!msi8_read_stream(reader,0,dos,sizeof(dos)))return unavailable;
 uint64_t at=exe_dword147(dos+60);
 if(dos[0]!='M'||dos[1]!='Z'||at<sizeof(dos)||at+sizeof(pe)>reader->bytes)return invalid;
 if(!msi8_read_stream(reader,at,pe,sizeof(pe)))return unavailable;
 unsigned machine=exe_word147(pe+4),sections=exe_word147(pe+6);
 unsigned optional=exe_word147(pe+20),flags=exe_word147(pe+22),magic=exe_word147(pe+24);
 if(exe_dword147(pe)!=0x4550||!(flags&2)||(flags&0x2000)||!sections||
    at+24+optional+40ull*sections>reader->bytes)return invalid;
 if(machine==0x14c)return magic==0x10b&&optional>=96?"x86 EXE":invalid;
 if(machine==0x8664)return magic==0x20b&&optional>=112?"x64 EXE":invalid;
 return "unrecognized EXE machine";
}
static const char *exe_source147(const char *source){
 char name[128]="Binary.";
 if(!source||!source[0]||len8(source)>=sizeof(name)-7)return "source unavailable";
 msi8_table table=msi8_table_open("Binary");
 unsigned matches=0;
 if(table.columns==2)for(unsigned row=0;row<table.rows;++row)
  if(equal8(msi8_text(&table,row,0),source))++matches;
 if(table.data.data)free8(table.data.data);
 if(matches!=1)return "source unavailable";
 append8(name,source,sizeof(name));
 msi8_stream_reader reader;
 if(!msi8_open_stream(name,&reader))return "source unavailable";
 const char *result=exe_header147(&reader);
 msi8_close_stream(&reader);
 return result;
}
static void require147(int condition,const char *message){if(!condition)fail8(message);}
static void *allocate_plan147(void *context,size_t bytes){(void)context;return alloc8(bytes);}
static void release_plan147(void *context,void *p){(void)context;free8(p);}
static const char *lookup_plan147(void *opaque,unsigned prefix,const char *name){
 msia_plan147 *plan=opaque;if(prefix){plan->condition_unsupported=1;return "";}return msip_get147(&plan->properties,name);
}
int msia_condition147(msia_plan147 *plan,const char *condition){plan->condition_unsupported=0;int result=msic_evaluate147(condition,lookup_plan147,plan);return plan->condition_unsupported?MSIC_ERROR147:result;}
static unsigned service_action147(const char *name){
 static const char *const operations[]={"StopServices","DeleteServices","InstallServices","StartServices"};
 for(unsigned i=0;i<4;i++)if(equal8(name,operations[i]))return 1u<<i;
 return 0;
}
static int standard147(const char *name){
 if(service_action147(name))return 1;
 static const char *const names[]={"AppSearch","FindRelatedProducts","LaunchConditions","ValidateProductID","CostInitialize","FileCost","CostFinalize","MigrateFeatureStates","InstallValidate","RemoveExistingProducts","InstallInitialize","ProcessComponents","UnpublishFeatures","RemoveRegistryValues","RemoveEnvironmentStrings","RemoveShortcuts","RemoveFiles","RemoveFolders","CreateFolders","InstallFiles","CreateShortcuts","WriteRegistryValues","WriteEnvironmentStrings","RegisterUser","RegisterProduct","PublishFeatures","PublishProduct","InstallFinalize"};
 for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i)if(equal8(name,names[i]))return 1;return 0;
}
static int guid147(const char *text){return win_product_guid147(text,0);}
static void metadata147(char *out,unsigned capacity,const char *value){require147(value[0]&&len8(value)<capacity,"MSI product metadata is missing or exceeds the supported bound.");copy8(out,value,capacity);}
void msia_close147(msia_plan147 *plan){
 if(!plan)return;require147(plan==active_plan147,"MSI session ownership is invalid.");
 if(plan->exe_arguments36)free8(plan->exe_arguments36);
 if(plan->actions)free8(plan->actions);if(plan->launches)free8(plan->launches);if(plan->directories)free8(plan->directories);if(plan->features)free8(plan->features);if(plan->components)free8(plan->components);if(plan->files)free8(plan->files);msip_destroy147(&plan->properties);msi8_database_close();active_plan147=0;free8(plan);
}
/* Even a property set later in the sequence can turn an optional standard
 * action into a required one. Reject ambiguous inputs before staging. */
static int assigned147(msia_plan147 *p,const char *name){
 for(unsigned i=0;i<p->action_count;i++){
  msia_action147 *a=p->actions+i;
  if((a->kind==MSIA_PROPERTY147||a->kind==MSIA_FIRST_PROPERTY147)&&equal8(a->source,name))return 1;
 }
 return 0;
}
static int supplied147(msia_plan147 *p,const char *name){
 return msip_get147(&p->properties,name)[0]||assigned147(p,name);
}
void msia_validate_inputs147(msia_plan147 *plan){
 for(unsigned i=0;i<plan->action_count;i++){
  msia_action147 *a=plan->actions+i;
  if(equal8(a->condition,"0"))continue;
  if(equal8(a->name,"ValidateProductID")){
   if(!msip_get147(&plan->properties,"ProductID")[0]||assigned147(plan,"ProductID")){
    require147(!supplied147(plan,"PIDKEY")&&!supplied147(plan,"PIDTemplate"),
               "ValidateProductID requires unsupported key validation. No installation was started.");
   }
  }
  if(!equal8(a->name,"MigrateFeatureStates"))continue;
  msi8_table t=msi8_table_open("Upgrade");
  require147(!t.rows||t.columns==7,"MigrateFeatureStates requires a valid Upgrade table.");
  for(unsigned r=0;r<t.rows;r++){
   int32_t flags=msi8_integer(&t,r,4);
   require147(flags>=0,"MigrateFeatureStates has invalid Upgrade attributes.");
   if(!(flags&1))continue;
   const char *code=msi8_text(&t,r,0),*property=msi8_text(&t,r,6);
   /* Only a fresh install in the same family can prove absence through
    * install_related147. Do not silently drop requested feature state. */
   char owner[39];
   require147(guid147(code)&&!case8(code,msip_get147(&plan->properties,"UpgradeCode"))&&
              !assigned147(plan,"UpgradeCode")&&property[0]&&!supplied147(plan,property)&&job8->command!=W8_UPDATE1410&&
              !(job8->command==W8_INSTALL&&win_component_owner1412(job8->product_root,owner,0)),
              "MigrateFeatureStates needs unsupported feature migration. No installation was started.");
  }
  if(t.data.data)free8(t.data.data);
 }
}
/* The sequence owns the borrowed strings. Each selected EXE gets an owned
   copy of its formatted arguments before any later property assignment. */
typedef struct {
 const msia_action147 *action;
 char *arguments;
} exe_step147;

static unsigned capture_exes147(msia_plan147 *plan,exe_step147 *steps){
 unsigned count=0,phase=0;
 for(unsigned i=0;i<plan->action_count;i++){
  const msia_action147 *a=plan->actions+i;
  if(a->kind==MSIA_STANDARD147&&!equal8(a->name,"InstallInitialize")&&!equal8(a->name,"InstallFinalize"))continue;
  int condition=msia_condition147(plan,a->condition);
  require147(condition!=MSIC_ERROR147,"MSI action condition could not be evaluated.");
  if(condition==MSIC_FALSE147)continue;
  if(a->kind==MSIA_STANDARD147){
   require147((phase==0&&equal8(a->name,"InstallInitialize"))||
              (phase==1&&equal8(a->name,"InstallFinalize")),"Invalid MSI transaction order.");
   ++phase;
   continue;
  }
  require147(a->kind==MSIA_DEFERRED_EXE147||a->kind==MSIA_PROPERTY147,"Unsupported action in MSI executable sequence.");
  /* Costing has not run. Passing no resolver rejects file and component
     references instead of treating an unresolved path as an empty value. */
  char formatted[4097];
  require147(!msip_format147(&plan->properties,a->target,formatted,sizeof(formatted),0,0),
             "Cannot format MSI executable arguments.");
  if(a->kind==MSIA_PROPERTY147){
   require147(!msip_set147(&plan->properties,a->source,formatted),"MSI property assignment failed during EXE planning.");
   continue;
  }
  require147(phase==1,"Deferred MSI executable outside installation transaction.");
  unsigned bytes=len8(formatted)+1;
  char *copy=alloc8(bytes);
  require147(copy!=0,"Not enough memory for MSI executable arguments.");
  memcpy(copy,formatted,bytes);
  steps[count++]=(exe_step147){a,copy};
 }
 require147(!count||phase==2,"MSI executable sequence lacks InstallFinalize.");
 return count;
}

static void print_unsigned147(unsigned n){
 char digits[12];unsigned at=sizeof(digits)-1;
 digits[at]=0;
 do{digits[--at]=(char)('0'+n%10);n/=10;}while(n);
 print8(digits+at);
}

/* Read-only plan. No executable or privilege request is admitted here.
   Never write the actual argument strings to the guest log. */
/* Explain a loader rejection from the actual PE section flags. This
 * diagnostic grants no execution rights and does not change the stream. */
static unsigned writable_code36(msi8_stream_reader *r){
 uint8_t dos[64],pe[26],section[40];
 if(r->bytes<sizeof(dos)||!msi8_read_stream(r,0,dos,sizeof(dos))||
    exe_word147(dos)!=0x5a4d)return 0;
 uint64_t off=exe_dword147(dos+60);
 if(off<64||off+sizeof(pe)>r->bytes||!msi8_read_stream(r,off,pe,sizeof(pe))||
    exe_dword147(pe)!=0x4550||exe_word147(pe+4)!=0x14c||
    exe_word147(pe+24)!=0x10b||exe_word147(pe+20)<96)return 0;
 unsigned n=exe_word147(pe+6);
 off+=24+exe_word147(pe+20);
 if(n>32||off+n*sizeof(section)>r->bytes)return 0;
 for(unsigned i=0;i<n;++i,off+=sizeof(section)){
  if(!msi8_read_stream(r,off,section,sizeof(section)))return 0;
  if((exe_dword147(section+36)&0xa0000000u)==0xa0000000u)return 1;
 }
 return 0;
}
static unsigned offer_exe18(msia_plan147 *plan,const exe_step147 *step,unsigned *wx){
 const char *source=step->action->source;
 char name[128]="Binary.";
 append8(name,source,sizeof(name));
 msi8_stream_reader r;
 if(!msi8_open_stream(name,&r))return 0;
 *wx=writable_code36(&r);
 w8_offer18 o={0};
 copy8(o.code,plan->code,sizeof(o.code));
 memcpy(o.package,plan->source_sha256,32);
 copy8(o.action.name,step->action->name,sizeof(o.action.name));
 copy8(o.action.binary,source,sizeof(o.action.binary));
 copy8(o.action.product,plan->product,sizeof(o.action.product));
 copy8(o.action.version,plan->version,sizeof(o.action.version));
 copy8(o.action.publisher,plan->publisher,sizeof(o.action.publisher));
 o.action.writable_code=*wx;
 o.action.sequence=step->action->sequence;
 o.action.argument_bytes=len8(step->arguments);
 o.arguments=(uintptr_t)step->arguments;
 o.bytes=(unsigned)r.bytes;
 unsigned ok=o.bytes&&o.bytes==r.bytes&&!sys8(W8_SYS_OFFER18,(uintptr_t)&o,0,0,0,0);
 uint8_t block[4088];
 unsigned reported=0;
 for(unsigned at=0;ok&&at<o.bytes;){
  unsigned n=o.bytes-at;
  if(n>sizeof(block))n=sizeof(block);
  ok=msi8_read_stream(&r,at,block,n)&&!sys8(W8_SYS_OFFER18,0,(uintptr_t)block,n,0,0);
  at+=n;
  unsigned percent=(unsigned)((uint64_t)at*100/o.bytes);
  if(ok&&percent>=reported+5){
   reported=percent;
   progress8(percent,"Reading embedded EXE for review only. No installation has started.");
  }
 }
 msi8_close_stream(&r);
 return ok;
}
/* Select an executable-only transaction after session properties have
 * been applied. Do not manufacture a File row or an InstallFiles step. */
unsigned msia_wrapper36(msia_plan147 *plan){
 if(!plan||plan!=active_plan147||!plan->wrapper36||plan->exe_arguments36)return 87;
 if(plan->service_actions||supplied147(plan,"Installed")||supplied147(plan,"REMOVE")||
    supplied147(plan,"REINSTALL")||supplied147(plan,"_EngacerRemove147")||
    supplied147(plan,"_EngacerRemoveDone147"))return 50;
 for(unsigned i=0;i<plan->launch_count;i++){
  int result=msia_condition147(plan,plan->launches[i].condition);
  if(result==MSIC_ERROR147)return 87;
  if(result==MSIC_FALSE147)return 1603;
 }
 /* Mixed packages require the regular file and registration transaction.
    Never silently discard a second payload or another custom action. */
 for(unsigned i=0;i<plan->action_count;i++){
  const msia_action147 *a=plan->actions+i;
  if(equal8(a->name,"InstallFiles")||
     (a->kind&&a->kind!=MSIA_DEFERRED_EXE147&&a->kind!=MSIA_PROPERTY147))return 50;
 }
 static const char *const excluded[]={"File","Registry","RemoveRegistry","Shortcut","ServiceInstall","ServiceControl","RemoveFile","MoveFiles","DuplicateFile","Environment"};
 for(unsigned i=0;i<sizeof(excluded)/sizeof(excluded[0]);i++){
  msi8_table t=msi8_table_open(excluded[i]);
  if(t.data.data)free8(t.data.data);
  if(t.rows)return 50;
 }
 exe_step147 *steps=calloc8(plan->action_count,sizeof(*steps));
 if(!steps)return 8;
 unsigned count=capture_exes147(plan,steps);
 unsigned result=50;
 if(count==1){
  const msia_action147 *a=steps[0].action;
  const char *image=exe_source147(a->source);
  unsigned machine=equal8(image,"x86 EXE")?0x14c:equal8(image,"x64 EXE")?0x8664:0;
  if(machine){
   plan->exe_index36=(unsigned)(a-plan->actions);
   plan->exe_arguments36=steps[0].arguments;
   plan->exe_machine36=machine;
   steps[0].arguments=0;
   result=0;
  }else result=193;
 }
 for(unsigned i=0;i<count;i++)if(steps[i].arguments)free8(steps[i].arguments);
 free8(steps);
 return result;
}

unsigned msia_review_wrapper36(msia_plan147 *plan){
 if(!plan||plan!=active_plan147||!plan->exe_arguments36||
    job8->command!=W8_PREVIEW||plan->exe_index36>=plan->action_count)return 87;
 exe_step147 step={plan->actions+plan->exe_index36,plan->exe_arguments36};
 print8("MSI planned EXE sequence=");print_unsigned147(step.action->sequence);
 print8(" action=");print8(step.action->name);
 print8(" argument-bytes=");print_unsigned147(len8(step.arguments));print8("\n");
 unsigned wx=0;
 if(!offer_exe18(plan,&step,&wx))return 13;
 copy8(job8->message,wx?"The native x86 loader cannot run this helper. It requests writable executable code. Staging only copies it.":
        "Stage only copies the helper. Starting it requires a separate choice.",sizeof(job8->message));
 print8(job8->message);
 return 50;
}

static msia_plan147 *prepare_database147(unsigned bytes,const uint8_t digest[32]){
 msia_plan147 *plan=calloc8(1,sizeof(*plan));
 require147(plan!=0,"Not enough memory for the MSI session.");
 active_plan147=plan;
 plan->properties=(msip_session147){.alloc=allocate_plan147,.release=release_plan147};
 plan->source_bytes=bytes;
 memcpy(plan->source_sha256,digest,32);
 msi8_table properties=msi8_table_open("Property");require147(properties.columns==2&&properties.rows<=256,"MSI Property layout exceeds the supported profile.");
 for(unsigned row=0;row<properties.rows;++row){const char *name=msi8_text(&properties,row,0),*value=msi8_text(&properties,row,1);for(unsigned prior=0;prior<row;++prior)require147(!equal8(name,msi8_text(&properties,prior,0)),"MSI Property keys are duplicated.");require147(msip_set147(&plan->properties,name,value)==0,"MSI Property name/value or allocation exceeds its bound.");}free8(properties.data.data);
 metadata147(plan->product,sizeof(plan->product),msip_get147(&plan->properties,"ProductName"));metadata147(plan->version,sizeof(plan->version),msip_get147(&plan->properties,"ProductVersion"));metadata147(plan->publisher,sizeof(plan->publisher),msip_get147(&plan->properties,"Manufacturer"));
 const char *code=msip_get147(&plan->properties,"ProductCode");require147(guid147(code),"MSI ProductCode is not a valid bounded GUID.");copy8(plan->code,code,sizeof(plan->code));for(unsigned i=0;plan->code[i];++i)if(plan->code[i]>='a'&&plan->code[i]<='f')plan->code[i]-=32;
 require147(win_product_make147(plan->product_root,sizeof(plan->product_root),plan->code),"MSI product root is invalid.");
 msi8_table custom=msi8_table_open("CustomAction");require147(custom.rows<=32&&(!custom.rows||(custom.columns>=4&&custom.columns<=5)),"MSI custom-action metadata exceeds its bound.");
 for(unsigned row=0;row<custom.rows;++row){
  const char *name=msi8_text(&custom,row,0);
  require147(name[0]&&len8(name)<=72&&!standard147(name),"MSI custom-action identity is invalid.");
  for(unsigned prior=0;prior<row;++prior)
   require147(!equal8(name,msi8_text(&custom,prior,0)),"MSI custom-action keys are duplicated.");
 }
 plan->custom_count=custom.rows;msi8_table sequence=msi8_table_open("InstallExecuteSequence");require147(sequence.columns==3&&sequence.rows&&sequence.rows<=128,"MSI execution sequence exceeds its supported bound.");plan->actions=calloc8(sequence.rows,sizeof(*plan->actions));require147(plan->actions!=0,"Not enough memory for the MSI action plan.");
 unsigned has_exe=0,user_exe=0;
 for(unsigned row=0;row<sequence.rows;++row){
  msia_action147 action={.name=msi8_text(&sequence,row,0),.condition=msi8_text(&sequence,row,1)};int32_t order=msi8_integer(&sequence,row,2);require147(order>0&&order<=32767,"MSI execution sequence number is unsupported.");action.sequence=(unsigned)order;
  require147(action.name[0]&&len8(action.name)<=72&&msia_condition147(plan,action.condition)!=MSIC_ERROR147,"MSI action name or condition is invalid/unsupported.");
  plan->service_actions|=service_action147(action.name);
  if(!standard147(action.name)){
   unsigned index=0;
   while(index<custom.rows&&!equal8(action.name,msi8_text(&custom,index,0)))++index;
   if(index==custom.rows){
    char reason[160]="Unsupported MSI action: ";
    append8(reason,action.name,sizeof(reason));
    append8(reason,". No installation was started.",sizeof(reason));
    fail8(reason);
   }
   /* The native installer runs InstallExecuteSequence. UI-only rows do not run. */
   action.kind=(unsigned)msi8_integer(&custom,index,1);
   action.source=msi8_text(&custom,index,2);action.target=msi8_text(&custom,index,3);
   if(action.kind==MSIA_DEFERRED_EXE147){
    unsigned length=0;
    require147(msip_name147(action.name,&length),"Invalid MSI executable action name.");
    has_exe=1;
   }else if(action.kind==MSIA_USER_EXE19){
    unsigned length=0;
    require147(!user_exe++&&msip_name147(action.name,&length)&&
               equal8(exe_source147(action.source),"x64 EXE"),
               "Expected one embedded x64 executable for this action.");
    require147(job8->command==W8_PREVIEW||job8->command==W8_INSTALL||job8->command==W8_REMOVE,
               "Maintenance of executable actions is unsupported.");
   }else if(action.kind!=MSIA_PROPERTY147&&action.kind!=MSIA_FIRST_PROPERTY147&&!msia_dll_type147(action.kind)){
    char reason[160]="Unsupported MSI action type ",digits[12];
    unsigned value=action.kind,count=0,at=len8(reason);
    do{digits[count++]=(char)('0'+value%10);value/=10;}while(value);
    while(count)reason[at++]=digits[--count];
    reason[at]=0;
    /* Low six bits select the action and its source. Preserve all option
       bits in the reported type and leave the admission decision unchanged. */
    if((action.kind&0x3f)==2){
     append8(reason," (",sizeof(reason));
     append8(reason,exe_source147(action.source),sizeof(reason));
     append8(reason,")",sizeof(reason));
    }
    append8(reason,". No installation was started.",sizeof(reason));
    fail8(reason);
   }
   unsigned n=0;
   require147(msip_name147(action.source,&n)&&len8(action.target)<=4096,
              "MSI custom-action source or target is invalid.");
   if(msia_dll_type147(action.kind))require147(msip_name147(action.target,&n),
                                             "MSI DLL export name is outside the supported profile.");
   if(custom.columns==5){
    int32_t flags=msi8_integer(&custom,index,4);
    require147(flags==INT32_MIN||!flags,"MSI extended custom-action flags are unsupported.");
   }
  }
  unsigned at=plan->action_count;for(unsigned i=0;i<plan->action_count;++i)require147(plan->actions[i].sequence!=action.sequence&&!equal8(plan->actions[i].name,action.name),"MSI action names or sequence positions are duplicated.");
  while(at&&plan->actions[at-1].sequence>action.sequence){plan->actions[at]=plan->actions[at-1];--at;}plan->actions[at]=action;++plan->action_count;
 }
 if(plan->service_actions&&msip_set147(&plan->properties,"VersionNT","1000"))
  fail8("Unable to initialize MSI platform properties.");
 if(plan->service_actions&&job8->command!=W8_PREVIEW&&job8->command!=W8_INSTALL&&job8->command!=W8_REMOVE)
  fail8("MSI service execution is unavailable. No changes were made.");
 free8(sequence.data.data);if(custom.data.data)free8(custom.data.data);
 if(user_exe){
  require147(!has_exe&&!plan->service_actions,"Mixed executable actions are unsupported.");
  for(unsigned i=0;i<plan->action_count;++i)
   require147(!plan->actions[i].kind||plan->actions[i].kind==MSIA_USER_EXE19,
              "Mixed custom actions are unsupported.");
 }
 plan->wrapper36=has_exe;
 if(job8->command==W8_PREVIEW||job8->command==W8_INSTALL||job8->command==W8_UPDATE1410)
  msia_validate_inputs147(plan);
 msi8_table launch=msi8_table_open("LaunchCondition");require147(launch.rows<=32&&(!launch.rows||launch.columns==2),"MSI launch conditions exceed their supported bound.");
 if(launch.rows){plan->launches=calloc8(launch.rows,sizeof(*plan->launches));require147(plan->launches!=0,"Not enough memory for MSI launch conditions.");for(unsigned row=0;row<launch.rows;++row){const char *condition=msi8_text(&launch,row,0),*message=msi8_text(&launch,row,1);require147(msia_condition147(plan,condition)!=MSIC_ERROR147&&len8(message)<=4096,"MSI launch condition/message is unsupported.");plan->launches[plan->launch_count++]=(msia_launch147){condition,message};}}
 if(launch.data.data)free8(launch.data.data);return plan;
}
unsigned msia_property_action147(msia_plan147 *plan,unsigned index){
 if(!plan||plan!=active_plan147||index>=plan->action_count||plan->actions[index].kind!=MSIA_PROPERTY147)return MSIP_PARAMETER147;
 msia_action147 *action=plan->actions+index;int condition=msia_condition147(plan,action->condition);if(condition==MSIC_ERROR147)return MSIP_PARAMETER147;if(condition==MSIC_FALSE147)return MSIP_OK147;
 char formatted[4097];unsigned status=msia_format147(plan,action->target,formatted,sizeof(formatted));return status?status:msip_set147(&plan->properties,action->source,formatted);
}

/* Read-only interpretation of the service rows. Admission stays separate. */
void msia_service_review147(msia_plan147 *p){
 if(!p->service_actions)return;
 msi8_table install=msi8_table_open("ServiceInstall"),control=msi8_table_open("ServiceControl");
 require147((!install.rows||install.columns==13)&&(!control.rows||control.columns==6),
            "Invalid MSI service table layout.");
 for(unsigned i=0;i<p->action_count;i++){
  msia_action147 *a=p->actions+i;
  if(equal8(a->name,"InstallServices"))break;
  if(a->kind==MSIA_PROPERTY147)
   require147(!msia_property_action147(p,i),"Invalid MSI service property.");
 }
 for(unsigned i=0;i<install.rows;i++){
  const char *component=msi8_text(&install,i,11);
  unsigned c=0;
  while(c<p->component_count&&!equal8(component,p->components[c].id))c++;
  require147(c<p->component_count,"Unknown MSI service component.");
  if(!p->components[c].selected)continue;
  unsigned f=0;
  while(f<p->file_count&&(p->files[f].component!=c||!equal8(p->files[f].id,p->components[c].key)))f++;
  char path[256],args[4097],name[256];
  require147(f<p->file_count&&p->files[f].selected&&!msia_file_path147(p,f,path),
             "MSI service has no selected executable key path.");
  require147(!msia_format147(p,msi8_text(&install,i,1),name,sizeof(name))&&name[0]&&
             !msia_format147(p,msi8_text(&install,i,10),args,sizeof(args)),
             "Invalid MSI service name or arguments.");
  print8("MSI service request: ");print8(name);print8("\nImage: ");print8(path);
  print8("\nArguments: ");print8(args);print8("\n");
 }
 for(unsigned i=0;i<control.rows;i++){
  int events=msi8_integer(&control,i,2);
  require147(events>0&&!(events&~0xbb),"Invalid MSI service control events.");
  print8("MSI service control: ");print8(msi8_text(&control,i,1));print8("\n");
 }
 if(install.data.data)free8(install.data.data);
 if(control.data.data)free8(control.data.data);

}

msia_plan147 *msia_prepare147(const void *source,unsigned bytes){
 require147(!active_plan147,"Only one MSI database session may be active in this worker.");
 msi8_database(source,bytes);
 uint8_t digest[32];
 engine_sha256(source,bytes,digest);
 return prepare_database147(bytes,digest);
}

msia_plan147 *msia_prepare_read147(msi8_read_source read,void *source,unsigned bytes,const uint8_t digest[32]){
 require147(!active_plan147,"Only one MSI database session may be active in this worker.");
 msi8_database_read(read,source,bytes);
 return prepare_database147(bytes,digest);
}
