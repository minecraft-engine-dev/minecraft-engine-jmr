#include "../include/javamgr/error.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void jmr_free_string(char* str) {
    if (str) free(str);
}

char* jmr_strdup(const char* s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char* p = (char*)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

char* jmr_err_string(const char* fmt, const char* detail) {
    size_t needed = strlen(fmt) + (detail ? strlen(detail) : 0) + 2;
    char* buf = (char*)malloc(needed);
    if (!buf) return NULL;
    snprintf(buf, needed, fmt, detail ? detail : "");
    return buf;
}
