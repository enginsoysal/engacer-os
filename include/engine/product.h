#ifndef ENGINE_PRODUCT_H
#define ENGINE_PRODUCT_H
/* Single-label, unjoined host name. Distributions may override this default. */
#ifndef ENGINE_HOST_LABEL
#define ENGINE_HOST_LABEL u"ENGACER"
#endif
#ifdef ENGINE_M10
#define ENGINE_PRODUCT_NAME "Engacer OS"
#define ENGINE_PRODUCT_UTF16 u"Engacer OS"
#else
#define ENGINE_PRODUCT_NAME "Engine OS"
#define ENGINE_PRODUCT_UTF16 u"Engine OS"
#endif
#endif
