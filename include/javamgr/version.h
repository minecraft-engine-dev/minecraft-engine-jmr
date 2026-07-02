#ifndef JAVAMGR_VERSION_H
#define JAVAMGR_VERSION_H

#include "common.h"
#include "info.h"

#ifdef __cplusplus
extern "C" {
#endif

JMR_EXPORT jmr_java_version jmr_java_version_parse(const char* str);
JMR_EXPORT int jmr_java_version_matches(const jmr_java_version* ver, const char* req);
JMR_EXPORT int jmr_java_version_cmp(const jmr_java_version* a, const jmr_java_version* b);

JMR_EXPORT jmr_java_info** jmr_filter_by_version(jmr_java_info** array, const char* req);
JMR_EXPORT jmr_java_info* jmr_best_match(jmr_java_info** array, const char* req);

#ifdef __cplusplus
}
#endif

#endif
