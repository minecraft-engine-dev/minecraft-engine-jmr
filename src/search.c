#include "../include/javamgr/search.h"
#include "internal.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifndef _WIN32
#include <unistd.h>
#endif

jmr_java_info* jmr_get_javahome(void) {
    char buf[1024];
    if (!jmr_get_env("JAVA_HOME", buf, sizeof(buf))) return NULL;
    return jmr_java_info_new(buf);
}

static int jmr_search_path_internal(jmr_java_info*** out) {
    char path_buf[16384];
    if (!jmr_get_env("PATH", path_buf, sizeof(path_buf))) return 0;

    int capacity = 128;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) return 0;

    const char* p = path_buf;
    char dir[1024];
    char sep = jmr_list_sep();

    while (*p) {
        int i = 0;
        while (*p && *p != sep && i < (int)sizeof(dir) - 1) dir[i++] = *p++;
        dir[i] = '\0';
        if (*p == sep) p++;

        char* java_path = jmr_path_join(dir, "java");
        if (!java_path) continue;
#ifdef _WIN32
        char* tmp = (char*)realloc(java_path, strlen(java_path) + 5);
        if (tmp) { strcat(tmp, ".exe"); java_path = tmp; }
#endif
        if (jmr_path_exists(java_path) && jmr_is_executable(java_path)) {
            jmr_java_info* info = jmr_java_info_new(java_path);
            if (info) {
                if (count >= capacity - 1) {
                    capacity *= 2;
                    jmr_java_info** newarr = (jmr_java_info**)realloc(results, capacity * sizeof(jmr_java_info*));
                    if (!newarr) break;
                    results = newarr;
                }
                results[count++] = info;
            }
        }
        free(java_path);
    }

    results[count] = NULL;

    jmr_java_info** deduped = jmr_dedup_and_filter_nested(results);
    free(results);

    if (out) *out = deduped;
    return count;
}

static int add_unique(jmr_java_info*** results, jmr_java_info* info) {
    if (!info || !results) return 0;
    int existing = *results ? jmr_java_info_get_array_len(*results) : 0;
    for (int i = 0; i < existing; i++) {
        const char* hp = jmr_java_info_get_homepath((*results)[i]);
        const char* hp2 = jmr_java_info_get_homepath(info);
        if (hp && hp2 && strcmp(hp, hp2) == 0) {
            jmr_java_info_free(info);
            return 0;
        }
    }
    jmr_java_info** newarr = (jmr_java_info**)calloc(existing + 2, sizeof(jmr_java_info*));
    if (!newarr) { jmr_java_info_free(info); return 0; }
    for (int i = 0; i < existing; i++) newarr[i] = (*results)[i];
    newarr[existing] = info;
    newarr[existing + 1] = NULL;
    free(*results);
    *results = newarr;
    return 1;
}

static void scan_quick_dir(jmr_java_info*** results, const char* dir) {
    if (!dir || !jmr_path_is_dir(dir)) return;
    jmr_dir_iter* iter = jmr_dir_open(dir);
    if (!iter) return;
    char* name;
    int is_dir;
    while (jmr_dir_next(iter, &name, &is_dir)) {
        if (!is_dir) { free(name); continue; }
        int found = 0;
        char* full = jmr_path_join(dir, name);
        if (full) {
            char* bin = jmr_path_join(full, "bin");
            if (bin) {
                char* java = jmr_path_join(bin, "java");
                free(bin);
                if (java) {
#ifdef _WIN32
                    size_t jl = strlen(java);
                    char* tmp = (char*)realloc(java, jl + 5);
                    if (tmp) { strcat(tmp, ".exe"); java = tmp; }
#endif
                    if (jmr_path_exists(java) && jmr_is_executable(java)) {
                        jmr_java_info* info = jmr_java_info_new(java);
                        if (info) add_unique(results, info);
                        found = 1;
                    }
                    free(java);
                }
            }
            free(full);
        }
        free(name);
        if (found) continue;
    }
    jmr_dir_close(iter);
}

static void add_java_home(jmr_java_info*** results) {
    char buf[1024];
    if (jmr_get_env("JAVA_HOME", buf, sizeof(buf))) {
        jmr_java_info* home_java = jmr_java_info_new(buf);
        if (home_java) add_unique(results, home_java);
    }
}

jmr_java_info** jmr_search_quick(void) {
    jmr_java_info** results = NULL;

    // 1. PATH scan
    jmr_search_path_internal(&results);

    // 2. JAVA_HOME
    add_java_home(&results);

    // 3. Known Java installation directories (shallow scan)
#ifdef _WIN32
    char buf[1024];

    // %ProgramFiles%\Eclipse Adoptium
    if (jmr_get_env("ProgramFiles", buf, sizeof(buf))) {
        char* ea = jmr_path_join(buf, "Eclipse Adoptium");
        if (ea) { scan_quick_dir(&results, ea); free(ea); }
    }

    // %ProgramFiles%\Java
    if (jmr_get_env("ProgramFiles", buf, sizeof(buf))) {
        char* java = jmr_path_join(buf, "Java");
        if (java) { scan_quick_dir(&results, java); free(java); }
    }

    // %ProgramFiles%\Amazon Corretto
    if (jmr_get_env("ProgramFiles", buf, sizeof(buf))) {
        char* ac = jmr_path_join(buf, "Amazon Corretto");
        if (ac) { scan_quick_dir(&results, ac); free(ac); }
    }

    // %ProgramFiles%\BellSoft
    if (jmr_get_env("ProgramFiles", buf, sizeof(buf))) {
        char* bs = jmr_path_join(buf, "BellSoft");
        if (bs) { scan_quick_dir(&results, bs); free(bs); }
    }

    // %ProgramFiles%\GraalVM
    if (jmr_get_env("ProgramFiles", buf, sizeof(buf))) {
        char* gv = jmr_path_join(buf, "GraalVM");
        if (gv) { scan_quick_dir(&results, gv); free(gv); }
    }

    // %PROGRAMFILES% also (64-bit on 32-bit, or vice versa)
    if (jmr_get_env("PROGRAMFILES", buf, sizeof(buf))) {
        char* pf = jmr_path_join(buf, "Eclipse Adoptium");
        if (pf) { scan_quick_dir(&results, pf); free(pf); }
        pf = jmr_path_join(buf, "Java");
        if (pf) { scan_quick_dir(&results, pf); free(pf); }
    }

    // %ProgramW6432%
    if (jmr_get_env("ProgramW6432", buf, sizeof(buf))) {
        char* pw = jmr_path_join(buf, "Eclipse Adoptium");
        if (pw) { scan_quick_dir(&results, pw); free(pw); }
    }

    // %ProgramFiles(x86)%
    if (jmr_get_env("ProgramFiles(x86)", buf, sizeof(buf))) {
        char* pf86 = jmr_path_join(buf, "Java");
        if (pf86) { scan_quick_dir(&results, pf86); free(pf86); }
    }

    // %APPDATA%\.minecraft\runtime
    if (jmr_get_env("APPDATA", buf, sizeof(buf))) {
        char* mc = jmr_path_join(buf, ".minecraft");
        if (mc) {
            char* rt = jmr_path_join(mc, "runtime");
            free(mc);
            if (rt) {
                if (jmr_path_is_dir(rt)) scan_quick_dir(&results, rt);
                free(rt);
            }
        }
    }

#elif defined(__linux__)
    scan_quick_dir(&results, "/usr/lib/jvm");
    scan_quick_dir(&results, "/usr/java");
#elif defined(__APPLE__)
    scan_quick_dir(&results, "/Library/Java/JavaVirtualMachines");
#endif

    return results;
}

jmr_java_info** jmr_search_full(void) {
    int total_capacity = 256;
    int total_count = 0;
    jmr_java_info** all = (jmr_java_info**)calloc(total_capacity, sizeof(jmr_java_info*));
    if (!all) return NULL;

    jmr_java_info** temp = NULL;
    int n = 0;

    temp = NULL; n = 0;
    jmr_search_path_internal(&temp);
    if (temp) {
        n = jmr_java_info_get_array_len(temp);
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

#ifdef _WIN32
    temp = NULL;
    n = jmr_search_registry(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_default_paths(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_microsoft_store(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_where(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_chocolatey(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_scoop(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_jetbrains(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }
#elif defined(__linux__)
    temp = NULL;
    n = jmr_search_linux_common(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_linux_sdkman(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_linux_jbang(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_linux_asdf(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_linux_minecraft(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }
#elif defined(__APPLE__)
    temp = NULL;
    n = jmr_search_macos_common(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_macos_java_home(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_macos_homebrew(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_macos_sdkman(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_macos_jbang(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_macos_asdf(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_macos_jetbrains(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }

    temp = NULL;
    n = jmr_search_macos_minecraft(&temp);
    if (temp) {
        for (int i = 0; i < n && total_count < total_capacity - 1; i++)
            all[total_count++] = temp[i];
        free(temp);
    }
#endif

    all[total_count] = NULL;
    jmr_java_info** deduped = jmr_dedup_and_filter_nested(all);
    free(all);
    return deduped;
}

jmr_java_info** jmr_search_deep(void) {
#ifdef _WIN32
    #ifdef JAVAMGR_EVERYTHING
        jmr_java_info** result = NULL;
        if (jmr_search_everything(&result) > 0) return result;
    #endif
#endif
    return jmr_search_full();
}

#ifdef JAVAMGR_PARALLEL
jmr_java_info** jmr_parallel_full_search(void) {
    return jmr_search_full();
}
#endif

jmr_java_info** jmr_dedup_and_filter_nested(jmr_java_info** array) {
    if (!array) return NULL;
    int count = jmr_java_info_get_array_len(array);
    if (count == 0) {
        jmr_java_info** result = (jmr_java_info**)calloc(1, sizeof(jmr_java_info*));
        if (result) result[0] = NULL;
        return result;
    }

    int* keep = (int*)calloc(count, sizeof(int));
    if (!keep) return NULL;
    for (int i = 0; i < count; i++) keep[i] = 1;

    for (int i = 0; i < count; i++) {
        if (!keep[i]) continue;
        const char* home_i = jmr_java_info_get_homepath(array[i]);
        if (!home_i) continue;

        for (int j = i + 1; j < count; j++) {
            if (!keep[j]) continue;
            const char* home_j = jmr_java_info_get_homepath(array[j]);
            if (!home_j) continue;

            if (strcmp(home_i, home_j) == 0) {
                keep[j] = 0;
                continue;
            }

            if (strstr(home_j, home_i) == home_j) {
                keep[j] = 0;
            } else if (strstr(home_i, home_j) == home_i) {
                keep[i] = 0;
                break;
            }
        }
    }

    int new_count = 0;
    for (int i = 0; i < count; i++) if (keep[i]) new_count++;

    jmr_java_info** result = (jmr_java_info**)calloc(new_count + 1, sizeof(jmr_java_info*));
    if (!result) { free(keep); return NULL; }

    int idx = 0;
    for (int i = 0; i < count; i++) {
        if (keep[i]) result[idx++] = array[i];
        else jmr_java_info_free(array[i]);
    }
    result[idx] = NULL;

    free(keep);
    return result;
}

jmr_java_info** jmr_merge_arrays(jmr_java_info** a, int na, jmr_java_info** b, int nb) {
    jmr_java_info** result = (jmr_java_info**)calloc(na + nb + 1, sizeof(jmr_java_info*));
    if (!result) return NULL;
    int idx = 0;
    for (int i = 0; i < na; i++) result[idx++] = a[i];
    for (int i = 0; i < nb; i++) result[idx++] = b[i];
    result[idx] = NULL;
    return result;
}
