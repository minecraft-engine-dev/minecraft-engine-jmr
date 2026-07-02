#ifndef JAVAMGR_DOWNLOAD_H
#define JAVAMGR_DOWNLOAD_H

#include "common.h"
#include "error.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jmr_java_download jmr_java_download;

JMR_EXPORT jmr_java_download* jmr_java_download_new(const char* url, const char* dest);
JMR_EXPORT void jmr_java_download_free(jmr_java_download* dl);

JMR_EXPORT const char* jmr_java_download_start(jmr_java_download* dl);
JMR_EXPORT double jmr_java_download_progress(jmr_java_download* dl);
JMR_EXPORT int jmr_java_download_is_complete(jmr_java_download* dl);
JMR_EXPORT int jmr_java_download_is_running(jmr_java_download* dl);
JMR_EXPORT const char* jmr_java_download_wait(jmr_java_download* dl);
JMR_EXPORT const char* jmr_java_download_cancel(jmr_java_download* dl);

#ifdef __cplusplus
}
#endif

#endif
