extern void fail(unsigned code);
extern void marker(unsigned code);
extern int accept(unsigned,void*);
void trigger(unsigned code){
    __try{
      __try{ fail(code); marker(1); }
      __finally{ marker(2); }
    } __except(accept(code,__exception_info())){ marker(3); }
}
