#ifndef ENGINE_MESSAGE_BOX36_H
#define ENGINE_MESSAGE_BOX36_H
#include <stdint.h>
typedef struct {
 uint32_t size;
 uintptr_t owner,module;
 const uint16_t *text,*caption;
 uint32_t flags;
 uintptr_t icon,context,callback;
 uint32_t language;
} box_params36;
_Static_assert(sizeof(box_params36)==(sizeof(uintptr_t)==4?40:80),"MSGBOXPARAMSW layout");
static const uint8_t groups36[][3]={{1},{1,2},{3,4,5},{6,7,2},{6,7},{4,2},{2,10,11}};
static const uint16_t *const labels36[]={0,u"OK",u"Cancel",u"Abort",u"Retry",u"Ignore",u"Yes",u"No",0,0,u"Try Again",u"Continue"};
#endif
