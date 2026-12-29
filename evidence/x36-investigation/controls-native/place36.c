/* Compile with kernel/desktop/window.c -DENGINE_M9 -DENGINE_M92 -Iinclude */
#include <engine/desktop/window.h>
#include <assert.h>
int main(void){
 desktop_model m;
 desktop_init(&m,1024,768);
 uint64_t t=desktop_open(&m,1,(desktop_rect){140,150,400,48});
 assert(t&&desktop_lookup(&m,t)->bounds.height==200);
 for(int i=-100;i<1000;i++){
  desktop_rect r={140,150,400,i};
  assert(desktop_place_client(&m,t,r));
  int h=i<42?42:i>708?708:i;
  if(desktop_lookup(&m,t)->bounds.height!=h)return 3;
  unsigned before=m.changes;
  assert(desktop_place_client(&m,t,r)&&m.changes==before);
  assert(desktop_place(&m,t,r));
  assert(desktop_lookup(&m,t)->bounds.height==(h<200?200:h));
 }
 assert(!desktop_place_client(&m,t+1,(desktop_rect){0}));
 return 0;
}

