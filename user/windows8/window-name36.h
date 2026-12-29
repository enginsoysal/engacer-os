#ifndef ENGINE_WINDOW_NAME36_H
#define ENGINE_WINDOW_NAME36_H
/* The caller holds the window record while copying its registered class. */
static inline int copy_class_name36(const uint16_t *name,uint16_t *out,int cap){
 int n=0;
 while(n<cap-1&&name[n]){out[n]=name[n];++n;}
 out[n]=0;
 return n;
}
#endif
