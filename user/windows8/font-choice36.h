/* LOGFONTW is pointer-free and shared by the two ABIs. */
#include <engine/ui/font-metrics148.h>
typedef struct {int32_t height,width,escapement,orientation,weight;uint8_t italic,underline,strike,charset,out_precision,clip_precision,quality,pitch;uint16_t face[32];} logfont148;
_Static_assert(sizeof(logfont148)==92,"LOGFONTW layout");
static unsigned font_choice36(logfont148 logical,unsigned (*query)(unsigned,ui_font_metrics148*),ui_font_metrics148 *out){
 if(logical.width||logical.escapement||logical.orientation||logical.italic){return 50;}if(logical.weight<0||logical.weight>1000){return 87;}logical.face[31]=0;
 unsigned sizes[4]={14,16,21,28};uint64_t best=UINT64_MAX;ui_font_metrics148 chosen={0};
 int64_t desired=logical.height<0?-(int64_t)logical.height:logical.height;if(!desired)desired=16;int weight=logical.weight?logical.weight:400;
 for(unsigned i=0;i<4;++i){ui_font_metrics148 m;if(!query(sizes[i],&m))return 87;int64_t distance=(logical.height>0?m.height:m.em)-desired;if(distance<0)distance=-distance;int wd=(int)m.weight-weight;if(wd<0)wd=-wd;uint64_t score=(uint64_t)distance*1024+(unsigned)wd;if(score<best){best=score;chosen=m;}}
 *out=chosen;
 return 0;
}
