#include "../include/javamgr/cache.h"
#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct jmr_java_cache {
    jmr_java_info** data;
    time_t timestamp;
    unsigned long ttl;
};

jmr_java_cache* jmr_java_cache_new(unsigned long ttl_seconds) {
    jmr_java_cache* c = (jmr_java_cache*)calloc(1, sizeof(jmr_java_cache));
    if (!c) return NULL;
    c->ttl = ttl_seconds > 0 ? ttl_seconds : JMR_CACHE_TTL_DEFAULT;
    c->data = NULL;
    c->timestamp = 0;
    return c;
}

void jmr_java_cache_free(jmr_java_cache* cache) {
    if (!cache) return;
    if (cache->data) jmr_java_info_array_free(cache->data);
    free(cache);
}

static int is_expired(const jmr_java_cache* cache, time_t now) {
    return (now - cache->timestamp) >= (time_t)cache->ttl;
}

jmr_java_info** jmr_java_cache_get_or_refresh(jmr_java_cache* cache, jmr_search_callback cb) {
    if (!cache) return NULL;
    time_t now = time(NULL);
    if (cache->data && !is_expired(cache, now)) {
        return cache->data;
    }
    if (cb) {
        jmr_java_info** newdata = cb();
        if (cache->data) jmr_java_info_array_free(cache->data);
        cache->data = newdata;
        cache->timestamp = now;
    }
    return cache->data;
}

jmr_java_info** jmr_java_cache_force_refresh(jmr_java_cache* cache, jmr_search_callback cb) {
    if (!cache) return NULL;
    if (cb) {
        jmr_java_info** newdata = cb();
        if (cache->data) jmr_java_info_array_free(cache->data);
        cache->data = newdata;
        cache->timestamp = time(NULL);
    }
    return cache->data;
}

void jmr_java_cache_invalidate(jmr_java_cache* cache) {
    if (!cache) return;
    if (cache->data) {
        jmr_java_info_array_free(cache->data);
        cache->data = NULL;
    }
    cache->timestamp = 0;
}
