#ifndef JAVAMGR_INTERNAL_H
#define JAVAMGR_INTERNAL_H

#include "../include/javamgr/info.h"
#include "../include/javamgr/error.h"

struct jmr_java_info {
    char* name;
    char* version;
    char* path;
    char* vendor;
    char* architecture;
    char* java_home;
    jmr_java_version parsed;
    int is_jdk;
    char** capabilities;
    int capabilities_count;
};

char* jmr_strdup(const char* s);
char* jmr_err_string(const char* fmt, const char* detail);

jmr_java_info* jmr_java_info_new(const char* path);

int jmr_read_release(const char* java_home, jmr_java_info* info);
int jmr_read_version(const char* java_exe, jmr_java_info* info);
int jmr_detect_jdk(const char* java_home, char*** capabilities, int* count);

int jmr_search_path(jmr_java_info*** out);
int jmr_search_registry(jmr_java_info*** out);
int jmr_search_default_paths(jmr_java_info*** out);
int jmr_search_microsoft_store(jmr_java_info*** out);
int jmr_search_where(jmr_java_info*** out);
int jmr_search_chocolatey(jmr_java_info*** out);
int jmr_search_scoop(jmr_java_info*** out);
int jmr_search_jetbrains(jmr_java_info*** out);
int jmr_search_linux_common(jmr_java_info*** out);
int jmr_search_linux_sdkman(jmr_java_info*** out);
int jmr_search_linux_jbang(jmr_java_info*** out);
int jmr_search_linux_asdf(jmr_java_info*** out);
int jmr_search_linux_minecraft(jmr_java_info*** out);
int jmr_search_macos_common(jmr_java_info*** out);
int jmr_search_macos_java_home(jmr_java_info*** out);
int jmr_search_macos_homebrew(jmr_java_info*** out);
int jmr_search_macos_sdkman(jmr_java_info*** out);
int jmr_search_macos_jbang(jmr_java_info*** out);
int jmr_search_macos_asdf(jmr_java_info*** out);
int jmr_search_macos_jetbrains(jmr_java_info*** out);
int jmr_search_macos_minecraft(jmr_java_info*** out);

jmr_java_info** jmr_merge_arrays(jmr_java_info** a, int na, jmr_java_info** b, int nb);
jmr_java_info** jmr_dedup_and_filter_nested(jmr_java_info** array);

#ifdef _WIN32
#ifdef JAVAMGR_EVERYTHING
int jmr_search_everything(jmr_java_info*** out);
#endif
#endif

#endif
