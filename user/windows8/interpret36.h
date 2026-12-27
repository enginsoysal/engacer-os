#ifndef ENGINE_INTERPRET36_H
#define ENGINE_INTERPRET36_H
#include <engine/winpe32_1410.h>
typedef struct interp36 interp36;
typedef struct {
 uint64_t steps;
 unsigned fault,pc,exit_code;
 char module[128],symbol[128];
} result36;
typedef unsigned (*bridge36)(interp36*,const char*,const char*);
unsigned interpret36(win_pe32_read1410,void*,unsigned,bridge36,result36*);
unsigned load_word36(interp36*,unsigned,unsigned*);
unsigned allocate36(interp36*,unsigned,unsigned);
unsigned release36(interp36*,unsigned,unsigned);
unsigned capacity36(interp36*,unsigned,unsigned);
unsigned view36(interp36*,void*,unsigned,unsigned);
void *unview36(interp36*,unsigned);
unsigned image36(interp36*);
void *span36(interp36*,unsigned,unsigned,unsigned);
unsigned string36(interp36*,unsigned,unsigned,char*,unsigned);
unsigned gate36(interp36*,const char*,const char*);
unsigned return36(interp36*,unsigned,unsigned);
void terminate36(interp36*,unsigned);
#endif
