#include "../include/javamgr/version.h"
#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

jmr_java_version jmr_java_version_parse(const char* str) {
    jmr_java_version v = {0, 0, 0, 0};
    if (!str || !*str) return v;

    const char* p = str;

    while (*p && !isdigit((unsigned char)*p)) p++;
    if (!*p) return v;

    v.major = atoi(p);
    while (*p && *p != '.') p++;
    if (!*p) return v;
    p++;

    v.minor = atoi(p);
    while (*p && *p != '.') p++;
    if (!*p) return v;
    p++;

    v.patch = atoi(p);
    while (*p && *p != '_') p++;
    if (*p == '_') {
        p++;
        v.security = atoi(p);
    }

    return v;
}

static int version_matches_exact(const jmr_java_version* ver, int major, int minor, int patch) {
    if (ver->major != major) return 0;
    if (minor >= 0 && ver->minor != minor) return 0;
    if (patch >= 0 && ver->patch != patch) return 0;
    return 1;
}

int jmr_java_version_matches(const jmr_java_version* ver, const char* req) {
    if (!ver || !req) return 0;

    int major = 0, minor = -1, patch = -1;
    const char* p = req;

    while (*p && !isdigit((unsigned char)*p)) p++;
    if (!*p) return 0;
    major = atoi(p);

    while (*p && *p != '.') p++;
    if (*p == '.') {
        p++;
        minor = atoi(p);
        while (*p && *p != '.') p++;
        if (*p == '.') {
            p++;
            patch = atoi(p);
        }
    }

    return version_matches_exact(ver, major, minor, patch);
}

int jmr_java_version_cmp(const jmr_java_version* a, const jmr_java_version* b) {
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    if (a->major != b->major) return a->major - b->major;
    if (a->minor != b->minor) return a->minor - b->minor;
    if (a->patch != b->patch) return a->patch - b->patch;
    if (a->security != b->security) return a->security - b->security;
    return 0;
}

jmr_java_info** jmr_filter_by_version(jmr_java_info** array, const char* req) {
    if (!array || !req) return NULL;
    int count = jmr_java_info_get_array_len(array);
    int match_count = 0;
    jmr_java_info** result = (jmr_java_info**)calloc(count + 1, sizeof(jmr_java_info*));
    if (!result) return NULL;

    for (int i = 0; i < count; i++) {
        const jmr_java_version* v = jmr_java_info_get_parsed_version(array[i]);
        if (v && jmr_java_version_matches(v, req)) {
            result[match_count++] = array[i];
        }
    }
    result[match_count] = NULL;
    return result;
}

jmr_java_info* jmr_best_match(jmr_java_info** array, const char* req) {
    if (!array || !req) return NULL;
    jmr_java_info** filtered = jmr_filter_by_version(array, req);
    if (!filtered) return NULL;

    jmr_java_info* best = NULL;
    const jmr_java_version* best_ver = NULL;

    for (int i = 0; filtered[i]; i++) {
        const jmr_java_version* v = jmr_java_info_get_parsed_version(filtered[i]);
        if (!v) continue;
        if (!best || jmr_java_version_cmp(v, best_ver) > 0) {
            best = filtered[i];
            best_ver = v;
        }
    }

    free(filtered);
    return best;
}
