#ifndef JAVAMGR_COMMON_H
#define JAVAMGR_COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(_WIN64)
    #if defined(JAVAMGR_BUILD_SHARED)
        #define JMR_EXPORT __declspec(dllexport)
    #elif defined(JAVAMGR_USE_SHARED)
        #define JMR_EXPORT __declspec(dllimport)
    #else
        #define JMR_EXPORT
    #endif
#else
    #define JMR_EXPORT __attribute__((visibility("default")))
#endif

#ifndef JMR_CACHE_TTL_DEFAULT
#define JMR_CACHE_TTL_DEFAULT 300
#endif

#ifndef JMR_MAX_SEARCH_DEPTH
#define JMR_MAX_SEARCH_DEPTH 6
#endif

#ifdef __cplusplus
}
#endif

#endif
