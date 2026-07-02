#ifndef JAVAMGR_SEARCH_H
#define JAVAMGR_SEARCH_H

#include "common.h"
#include "info.h"

#ifdef __cplusplus
extern "C" {
#endif

JMR_EXPORT jmr_java_info* jmr_get_javahome(void);
JMR_EXPORT jmr_java_info** jmr_search_quick(void);
JMR_EXPORT jmr_java_info** jmr_search_full(void);
JMR_EXPORT jmr_java_info** jmr_search_deep(void);

#ifdef JAVAMGR_PARALLEL
JMR_EXPORT jmr_java_info** jmr_parallel_full_search(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
