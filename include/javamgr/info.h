#ifndef JAVAMGR_INFO_H
#define JAVAMGR_INFO_H

#include "common.h"
#include "error.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int major;
    int minor;
    int patch;
    int security;
} jmr_java_version;

typedef struct jmr_java_info jmr_java_info;

JMR_EXPORT const char* jmr_java_info_get_name(const jmr_java_info* info);
JMR_EXPORT const char* jmr_java_info_get_version(const jmr_java_info* info);
JMR_EXPORT const char* jmr_java_info_get_path(const jmr_java_info* info);
JMR_EXPORT const char* jmr_java_info_get_vendor(const jmr_java_info* info);
JMR_EXPORT const char* jmr_java_info_get_architecture(const jmr_java_info* info);
JMR_EXPORT const char* jmr_java_info_get_homepath(const jmr_java_info* info);
JMR_EXPORT const jmr_java_version* jmr_java_info_get_parsed_version(const jmr_java_info* info);

JMR_EXPORT int jmr_java_info_is_jdk(const jmr_java_info* info);
JMR_EXPORT const char* const* jmr_java_info_get_capabilities(const jmr_java_info* info);
JMR_EXPORT int jmr_java_info_matches_version(const jmr_java_info* info, const char* req);

JMR_EXPORT const char* jmr_java_info_execute(const jmr_java_info* info, const char* args);
JMR_EXPORT const char* jmr_java_info_execute_with_output(const jmr_java_info* info, const char* args);
JMR_EXPORT const char* jmr_java_info_execute_with_error(const jmr_java_info* info, const char* args);

JMR_EXPORT int jmr_java_info_get_array_len(jmr_java_info** array);
JMR_EXPORT void jmr_java_info_free(jmr_java_info* info);
JMR_EXPORT void jmr_java_info_array_free(jmr_java_info** array);

#ifdef __cplusplus
}
#endif

#endif
