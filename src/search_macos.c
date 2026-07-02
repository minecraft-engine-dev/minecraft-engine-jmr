#include "internal.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#if defined(__APPLE__)

static int add_result(jmr_java_info*** arr, int* count, int* capacity, const char* path) {
    if (!path || !jmr_path_exists(path)) return 0;
    jmr_java_info* info = jmr_java_info_new(path);
    if (!info) return 0;

    if (*count >= *capacity - 1) {
        *capacity *= 2;
        jmr_java_info** newarr = (jmr_java_info**)realloc(*arr, *capacity * sizeof(jmr_java_info*));
        if (!newarr) { jmr_java_info_free(info); return 0; }
        *arr = newarr;
    }
    (*arr)[(*count)++] = info;
    (*arr)[*count] = NULL;
    return 1;
}

static int find_java_in_tree(const char* root, jmr_java_info*** results, int* count, int* capacity, int max_depth) {
    typedef struct { char* path; int depth; } DirEntry;
    DirEntry* queue = (DirEntry*)calloc(1024, sizeof(DirEntry));
    if (!queue) return 0;
    int qcap = 1024, qhead = 0, qtail = 0;
    queue[qtail].path = jmr_strdup(root);
    queue[qtail].depth = 0;
    qtail++;

    static const char* exclude_folders[] = {
        "node_modules", ".git", "__pycache__", "vendor", "cache", "temp", "tmp", "logs", "log", NULL
    };

    int found = 0;

    while (qhead < qtail) {
        DirEntry cur = queue[qhead++];
        if (cur.depth > max_depth) { free(cur.path); continue; }

        char* java_path = jmr_path_join(cur.path, "java");
        if (java_path && jmr_path_exists(java_path) && jmr_is_executable(java_path)) {
            if (add_result(results, count, capacity, java_path)) found = 1;
            free(java_path);
            free(cur.path);
            continue;
        }
        free(java_path);

        if (cur.depth < max_depth) {
            jmr_dir_iter* iter = jmr_dir_open(cur.path);
            if (iter) {
                char* name;
                int is_dir;
                while (jmr_dir_next(iter, &name, &is_dir)) {
                    if (!is_dir) { free(name); continue; }

                    int skip = 0;
                    for (int k = 0; exclude_folders[k]; k++) {
                        if (strstr(name, exclude_folders[k])) { skip = 1; break; }
                    }
                    if (skip) { free(name); continue; }

                    char* full = jmr_path_join(cur.path, name);
                    if (full) {
                        if (qtail >= qcap) {
                            qcap *= 2;
                            DirEntry* newq = (DirEntry*)realloc(queue, qcap * sizeof(DirEntry));
                            if (newq) queue = newq; else { free(full); free(name); break; }
                        }
                        queue[qtail].path = full;
                        queue[qtail].depth = cur.depth + 1;
                        qtail++;
                    }
                    free(name);
                }
                jmr_dir_close(iter);
            }
        }
        free(cur.path);
    }

    free(queue);
    return found;
}

int jmr_search_macos_common(jmr_java_info*** out) {
    int capacity = 64;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) return 0;

    static const char* dirs[] = {
        "/Library/Java/JavaVirtualMachines",
        "/System/Library/Java/JavaVirtualMachines",
        NULL
    };

    for (int i = 0; dirs[i]; i++) {
        if (jmr_path_is_dir(dirs[i])) {
            jmr_dir_iter* iter = jmr_dir_open(dirs[i]);
            if (iter) {
                char* name;
                int is_dir;
                while (jmr_dir_next(iter, &name, &is_dir)) {
                    if (is_dir) {
                        char* contents = jmr_path_join(dirs[i], name);
                        if (contents) {
                            char* home = jmr_path_join(contents, "Contents");
                            free(contents);
                            if (home) {
                                char* home_dir = jmr_path_join(home, "Home");
                                free(home);
                                if (home_dir) {
                                    find_java_in_tree(home_dir, &results, &count, &capacity, 2);
                                    free(home_dir);
                                }
                            }
                        }
                    }
                    free(name);
                }
                jmr_dir_close(iter);
            }
        }
    }

    char home_dir[1024];
    if (jmr_get_env("HOME", home_dir, sizeof(home_dir))) {
        char* user_jvms = jmr_path_join(home_dir, "Library");
        if (user_jvms) {
            char* lib_java = jmr_path_join(user_jvms, "Java");
            free(user_jvms);
            if (lib_java) {
                char* jvms = jmr_path_join(lib_java, "JavaVirtualMachines");
                free(lib_java);
                if (jvms) {
                    if (jmr_path_is_dir(jvms)) {
                        jmr_dir_iter* iter = jmr_dir_open(jvms);
                        if (iter) {
                            char* name;
                            int is_dir;
                            while (jmr_dir_next(iter, &name, &is_dir)) {
                                if (is_dir) {
                                    char* contents = jmr_path_join(jvms, name);
                                    if (contents) {
                                        char* home_sub = jmr_path_join(contents, "Contents");
                                        free(contents);
                                        if (home_sub) {
                                            char* home_final = jmr_path_join(home_sub, "Home");
                                            free(home_sub);
                                            if (home_final) {
                                                find_java_in_tree(home_final, &results, &count, &capacity, 2);
                                                free(home_final);
                                            }
                                        }
                                    }
                                }
                                free(name);
                            }
                            jmr_dir_close(iter);
                        }
                    }
                    free(jvms);
                }
            }
        }
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_macos_java_home(jmr_java_info*** out) {
    int capacity = 16;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) return 0;

    FILE* f = popen("/usr/libexec/java_home 2>/dev/null", "r");
    if (f) {
        char line[1024];
        while (fgets(line, sizeof(line), f)) {
            size_t len = strlen(line);
            while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
            if (len > 0 && jmr_path_is_dir(line)) {
                add_result(&results, &count, &capacity, line);
            }
        }
        pclose(f);
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_macos_homebrew(jmr_java_info*** out) {
    int capacity = 16;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) return 0;

    static const char* brew_paths[] = {
        "/usr/local/Cellar/openjdk",
        "/opt/homebrew/Cellar/openjdk",
        NULL
    };

    for (int i = 0; brew_paths[i]; i++) {
        if (jmr_path_is_dir(brew_paths[i])) {
            find_java_in_tree(brew_paths[i], &results, &count, &capacity, 2);
        }
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_macos_sdkman(jmr_java_info*** out) {
    char home[1024];
    if (!jmr_get_env("HOME", home, sizeof(home))) return 0;

    char* sdkman = jmr_path_join(home, ".sdkman");
    if (!sdkman) return 0;
    char* candidates = jmr_path_join(sdkman, "candidates");
    free(sdkman);
    if (!candidates) return 0;
    char* java_dir = jmr_path_join(candidates, "java");
    free(candidates);
    if (!java_dir) return 0;

    if (!jmr_path_is_dir(java_dir)) { free(java_dir); return 0; }

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(java_dir); return 0; }

    find_java_in_tree(java_dir, &results, &count, &capacity, 3);
    free(java_dir);

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_macos_jbang(jmr_java_info*** out) {
    char home[1024];
    if (!jmr_get_env("HOME", home, sizeof(home))) return 0;

    char* jbang = jmr_path_join(home, ".jbang");
    if (!jbang) return 0;
    char* cache = jmr_path_join(jbang, "cache");
    free(jbang);
    if (!cache) return 0;
    char* jdks = jmr_path_join(cache, "jdks");
    free(cache);
    if (!jdks) return 0;

    if (!jmr_path_is_dir(jdks)) { free(jdks); return 0; }

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(jdks); return 0; }

    find_java_in_tree(jdks, &results, &count, &capacity, 3);
    free(jdks);

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_macos_asdf(jmr_java_info*** out) {
    char home[1024];
    if (!jmr_get_env("HOME", home, sizeof(home))) return 0;

    char* asdf = jmr_path_join(home, ".asdf");
    if (!asdf) return 0;
    char* installs = jmr_path_join(asdf, "installs");
    free(asdf);
    if (!installs) return 0;
    char* java_dir = jmr_path_join(installs, "java");
    free(installs);
    if (!java_dir) return 0;

    if (!jmr_path_is_dir(java_dir)) { free(java_dir); return 0; }

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(java_dir); return 0; }

    find_java_in_tree(java_dir, &results, &count, &capacity, 3);
    free(java_dir);

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_macos_jetbrains(jmr_java_info*** out) {
    char home[1024];
    if (!jmr_get_env("HOME", home, sizeof(home))) return 0;

    char* support = jmr_path_join(home, "Library");
    if (!support) return 0;
    char* app_support = jmr_path_join(support, "Application Support");
    free(support);
    if (!app_support) return 0;
    char* jetbrains = jmr_path_join(app_support, "JetBrains");
    free(app_support);
    if (!jetbrains) return 0;

    if (!jmr_path_is_dir(jetbrains)) { free(jetbrains); return 0; }

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(jetbrains); return 0; }

    jmr_dir_iter* iter = jmr_dir_open(jetbrains);
    if (iter) {
        char* name;
        int is_dir;
        while (jmr_dir_next(iter, &name, &is_dir)) {
            if (is_dir) {
                char* product = jmr_path_join(jetbrains, name);
                if (product) {
                    char* jbr = jmr_path_join(product, "jbr");
                    free(product);
                    if (jbr) {
                        if (jmr_path_is_dir(jbr)) {
                            find_java_in_tree(jbr, &results, &count, &capacity, 3);
                        }
                        free(jbr);
                    }
                }
            }
            free(name);
        }
        jmr_dir_close(iter);
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    free(jetbrains);
    return count;
}

int jmr_search_macos_minecraft(jmr_java_info*** out) {
    char home[1024];
    if (!jmr_get_env("HOME", home, sizeof(home))) return 0;

    char* mc = jmr_path_join(home, ".minecraft");
    if (!mc) return 0;
    char* runtime = jmr_path_join(mc, "runtime");
    free(mc);
    if (!runtime) return 0;

    if (!jmr_path_is_dir(runtime)) { free(runtime); return 0; }

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(runtime); return 0; }

    find_java_in_tree(runtime, &results, &count, &capacity, 3);
    free(runtime);

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

#endif
