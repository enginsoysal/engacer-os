/* A loader-only process owns these tables. Never create a runnable thread.
 * Destroy the whole space on success and on every partial mapping failure. */
static __attribute__((noinline)) void pe32_release20(void){
 unsigned object=spaces142[active_space142]->object;
 process_objects142[object].live=0;
 release8();
 drop_process_object142(object);
}
static unsigned pe32_page20(uint32_t va){
 uint64_t *p=pte8(va,0);
 if(!p||(*p&5)!=5||((*p&2)&&!(*p&NX)))return 1;
 serial_text("PE32_PAGE");pe32_field20(va);pe32_field20(*p&UINT64_C(0x000ffffffffff000));
 pe32_field20(*p&(NX|7));serial_text("\n");
 return 0;
}
static int64_t pe32_inspect20(uint64_t result){
 if(input8.command!=W8_INSPECT||!path8(input8.source,0))return -5;
 /* Dispatch by the actual COFF machine. Other formats keep their own loader. */
 uint8_t dos[64],coff[6];
 const char *path=input8.source;
 if(exact8(path,0,dos,sizeof(dos))||memcmp(dos,"MZ",2)||
    exact8(path,win_pe32_u321410(dos+60),coff,sizeof(coff))||
    memcmp(coff,"PE\0\0",4)||win_pe32_u161410(coff+4)!=0x14c)return 0;
 win_pe32_image1410 image;
 if(!pe32_parse_file1410(path,&image)||image.directories[9].bytes||
    image.directories[13].bytes||image.directories[14].bytes){
  serial_text("PE32_REJECT headers\n");return -193;
 }
 unsigned caller=active_space142,target=1;
 while(target<SPACES142&&spaces142[target])++target;
 if(target==SPACES142)return -8;
 int object=new_process_object142();
 if(object<0)return -8;
 if(allocate_space142(target)){
  active_space142=caller;drop_process_object142((unsigned)object);return -8;
 }
 private_space142 *space=spaces142[target];
 process_object142 *child=process_objects142+object;
 space->object=(unsigned)object;space->compat_x86=1;
 child->parent_pid=spaces142[caller]->input.process_id;
 child->live=1;child->slot=target;child->compat_x86=1;
 input8.command=W8_INSPECT;input8.process_id=child->pid;
 copy8(input8.source,path,sizeof(input8.source));
 const uint32_t base=pe32_base36(&image);
 space->compat_image36=base;space->compat_size36=image.bytes;
 int64_t status=-8;
 if(prepare_space_tables1410())goto done;
 serial_text("PE32_MAP");pe32_field20(child->pid);pe32_field20(base);pe32_field20(image.preferred);
 pe32_field20(image.entry);pe32_field20(image.bytes);pe32_field20(cr3_8);serial_text("\n");
 for(unsigned i=0;i<image.sections;++i){
  const win_pe32_section1410 *s=image.section+i;
  serial_text("PE32_SECTION");pe32_field20(s->rva);pe32_field20(s->raw);
  pe32_field20(s->bytes);pe32_field20(s->size);pe32_field20(s->flags);serial_text("\n");
 }
 status=-193;
 if(pe32_map1410(path,&image)||pe32_install_thunks1410()){
  serial_text("PE32_REJECT mapping\n");goto done;
 }
 if(pe32_bind_imports1410(&image)){
  serial_text("PE32_REJECT imports\n");status=-127;goto done;
 }
 if(pe32_protect1410(base,&image)||pe32_page20(PE32_THUNKS1410))goto protection;
 for(uint32_t off=0;off<image.bytes&&off<128*4096;off+=4096)
  if(pe32_page20(base+off))goto protection;
 serial_text("PE32_READY");pe32_field20(child->pid);serial_text("\n");
 status=1;
 goto done;
protection:
 serial_text("PE32_REJECT protection\n");
done:
 pe32_release20();
 active_space142=caller;
 if(status==1){
  uint32_t report[]={base,image.bytes,image.sections,image.entry};
  if(user8(result,report,sizeof(report),1))return -998;
 }
 return status;
}
