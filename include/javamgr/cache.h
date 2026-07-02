#ifndef JAVAMGR_CACHE_H
#define JAVAMGR_CACHE_H

#include "common.h"
#include "info.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jmr_java_cache jmr_java_cache;
typedef jmr_java_info** (*jmr_search_callback)(void);

JMR_EXPORT jmr_java_cache* jmr_java_cache_new(unsigned long ttl_seconds);
JMR_EXPORT void jmr_java_cache_free(jmr_java_cache* cache);

JMR_EXPORT jmr_java_info** jmr_java_cache_get_or_refresh(jmr_java_cache* cache, jmr_search_callback cb);
JMR_EXPORT jmr_java_info** jmr_java_cache_force_refresh(jmr_java_cache* cache, jmr_search_callback cb);
JMR_EXPORT void jmr_java_cache_invalidate(jmr_java_cache* cache);

#ifdef __cplusplus
}
#endif

#endif
