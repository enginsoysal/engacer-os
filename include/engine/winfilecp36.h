#ifndef ENGINE_WINFILECP36_H
#define ENGINE_WINFILECP36_H
/* The desktop profile maps both Windows code-page selectors to UTF-8.
 * File mode remains process-local and independent of console settings. */
enum {WIN_ACP36=65001,WIN_OEMCP36=65001};
static inline unsigned win_file_cp36(unsigned oem){
 return oem?WIN_OEMCP36:WIN_ACP36;
}
#endif
