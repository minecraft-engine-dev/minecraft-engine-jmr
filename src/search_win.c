#include "internal.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#include <winreg.h>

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

static int scan_registry_key(HKEY root, const char* subkey, const char* value_name,
    jmr_java_info*** results, int* count, int* capacity)
{
    HKEY hKey;
    if (RegOpenKeyExA(root, subkey, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return 0;

    int found = 0;
    DWORD idx = 0;
    char key_name[256];
    DWORD key_name_len;

    while (1) {
        key_name_len = sizeof(key_name);
        LONG ret = RegEnumKeyExA(hKey, idx, key_name, &key_name_len, NULL, NULL, NULL, NULL);
        if (ret != ERROR_SUCCESS) break;
        idx++;

        HKEY hSub;
        if (RegOpenKeyExA(hKey, key_name, 0, KEY_READ, &hSub) != ERROR_SUCCESS) continue;

        char java_home[1024];
        DWORD java_home_len = sizeof(java_home);
        DWORD type;

        if (RegQueryValueExA(hSub, value_name, NULL, &type, (LPBYTE)java_home, &java_home_len) == ERROR_SUCCESS
            && type == REG_SZ)
        {
            java_home[java_home_len / sizeof(char)] = '\0';
            char* bin = jmr_path_join(java_home, "bin");
            if (bin) {
                char* java_exe = jmr_path_join(bin, "java.exe");
                free(bin);
                if (java_exe) {
                    if (jmr_path_exists(java_exe)) {
                        add_result(results, count, capacity, java_exe);
                        found = 1;
                    }
                    free(java_exe);
                }
            }
        }
        RegCloseKey(hSub);
    }

    RegCloseKey(hKey);
    return found;
}

int jmr_search_registry(jmr_java_info*** out) {
    int capacity = 64;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) return 0;

    static struct {
        HKEY root;
        const char* subkey;
        const char* value;
    } registry_paths[] = {
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\JavaSoft\\Java Development Kit", "JavaHome"},
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\JavaSoft\\Java Runtime Environment", "JavaHome"},
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\WOW6432Node\\JavaSoft\\Java Development Kit", "JavaHome"},
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\WOW6432Node\\JavaSoft\\Java Runtime Environment", "JavaHome"},
        {HKEY_CURRENT_USER,  "SOFTWARE\\JavaSoft\\Java Development Kit", "JavaHome"},
        {HKEY_CURRENT_USER,  "SOFTWARE\\JavaSoft\\Java Runtime Environment", "JavaHome"},
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\Azul Systems\\Zulu", "InstallationPath"},
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\BellSoft\\Liberica", "InstallationPath"},
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\Eclipse Adoptium\\Temurin", "Path"},
        {HKEY_LOCAL_MACHINE, "SOFTWARE\\Amazon Corretto", "InstallPath"},
    };

    for (int i = 0; i < (int)(sizeof(registry_paths)/sizeof(registry_paths[0])); i++) {
        scan_registry_key(registry_paths[i].root, registry_paths[i].subkey,
            registry_paths[i].value, &results, &count, &capacity);
    }

    HKEY hkGraal;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\GraalVM", 0, KEY_READ, &hkGraal) == ERROR_SUCCESS) {
        char graal_home[1024];
        DWORD len = sizeof(graal_home);
        if (RegQueryValueExA(hkGraal, "InstallPath", NULL, NULL, (LPBYTE)graal_home, &len) == ERROR_SUCCESS) {
            char* bin = jmr_path_join(graal_home, "bin");
            if (bin) {
                char* java_exe = jmr_path_join(bin, "java.exe");
                free(bin);
                if (java_exe) {
                    if (jmr_path_exists(java_exe))
                        add_result(&results, &count, &capacity, java_exe);
                    free(java_exe);
                }
            }
        }
        RegCloseKey(hkGraal);
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

static int bfs_search_root(const char* root_path, jmr_java_info*** results, int* count, int* capacity, int max_depth) {
    if (!jmr_path_is_dir(root_path)) return 0;

    static const char* java_keywords[] = {"java", "jdk", "jre", "jvm", "openjdk", "graalvm", NULL};
    static const char* exclude_folders[] = {
        "node_modules", ".git", "__pycache__", "vendor", "cache", "temp", "tmp", "logs", "log", NULL
    };

    typedef struct { char* path; int depth; } DirEntry;
    DirEntry* queue = NULL;
    int qcap = 1024, qhead = 0, qtail = 0;
    queue = (DirEntry*)calloc(qcap, sizeof(DirEntry));
    if (!queue) return 0;
    queue[qtail].path = jmr_strdup(root_path);
    queue[qtail].depth = 0;
    qtail++;

    int found = 0;

    while (qhead < qtail) {
        DirEntry cur = queue[qhead++];
        if (cur.depth > max_depth) { free(cur.path); continue; }

        char* java_exe = NULL;
        char* bin_path = jmr_path_join(cur.path, "bin");
        if (bin_path) {
            java_exe = jmr_path_join(bin_path, "java.exe");
            free(bin_path);
        }

        if (java_exe && jmr_path_exists(java_exe)) {
            if (add_result(results, count, capacity, java_exe)) found = 1;
            free(java_exe);
            free(cur.path);
            continue;
        }
        free(java_exe);

        if (cur.depth < max_depth) {
            jmr_dir_iter* iter = jmr_dir_open(cur.path);
            if (iter) {
                char* name;
                int is_dir;
                while (jmr_dir_next(iter, &name, &is_dir)) {
                    if (!is_dir) { free(name); continue; }

                    char lower[256];
                    int li = 0;
                    for (const char* p = name; *p && li < 255; p++)
                        lower[li++] = tolower((unsigned char)*p);
                    lower[li] = '\0';

                    int skip = 0;
                    for (int k = 0; exclude_folders[k]; k++) {
                        if (strstr(lower, exclude_folders[k])) { skip = 1; break; }
                    }
                    if (skip) { free(name); continue; }

                    int matched = 0;
                    for (int k = 0; java_keywords[k]; k++) {
                        if (strstr(lower, java_keywords[k])) { matched = 1; break; }
                    }

                    if (!matched) {
                        int has_digit = 0;
                        for (const char* p = lower; *p; p++) { if (isdigit((unsigned char)*p)) { has_digit = 1; break; } }
                        if (has_digit) {
                            int all_ok = 1;
                            for (const char* p = lower; *p; p++) {
                                if (!isdigit((unsigned char)*p) && *p != '.' && *p != '_' && *p != '-') { all_ok = 0; break; }
                            }
                            matched = all_ok;
                        }
                    }

                    if (matched) {
                        char* full = jmr_path_join(cur.path, name);
                        if (full) {
                            if (qtail >= qcap) {
                                qcap *= 2;
                                DirEntry* newq = (DirEntry*)realloc(queue, qcap * sizeof(DirEntry));
                                if (newq) queue = newq; else break;
                            }
                            queue[qtail].path = full;
                            queue[qtail].depth = cur.depth + 1;
                            qtail++;
                        }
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

int jmr_search_default_paths(jmr_java_info*** out) {
    int capacity = 64;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) return 0;

    char buf[1024];
    if (jmr_get_env("APPDATA", buf, sizeof(buf))) {
        char* mc_runtime = jmr_path_join(buf, ".minecraft");
        if (mc_runtime) {
            char* runtime = jmr_path_join(mc_runtime, "runtime");
            free(mc_runtime);
            if (runtime) {
                bfs_search_root(runtime, &results, &count, &capacity, 3);
                free(runtime);
            }
        }
    }

    if (jmr_get_env("LOCALAPPDATA", buf, sizeof(buf))) {
        bfs_search_root(buf, &results, &count, &capacity, JMR_MAX_SEARCH_DEPTH);
    }

    if (jmr_get_env("USERPROFILE", buf, sizeof(buf))) {
        bfs_search_root(buf, &results, &count, &capacity, JMR_MAX_SEARCH_DEPTH);
    }

    char drives[26][4];
    int nd = jmr_fixed_drives(drives, 26);
    for (int i = 0; i < nd; i++) {
        char* prog = jmr_path_join(drives[i], "Program Files");
        if (prog) {
            if (jmr_path_is_dir(prog)) bfs_search_root(prog, &results, &count, &capacity, 4);
            free(prog);
        }
        char* prog86 = jmr_path_join(drives[i], "Program Files (x86)");
        if (prog86) {
            if (jmr_path_is_dir(prog86)) bfs_search_root(prog86, &results, &count, &capacity, 4);
            free(prog86);
        }

        jmr_dir_iter* iter = jmr_dir_open(drives[i]);
        if (iter) {
            char* name;
            int is_dir;
            while (jmr_dir_next(iter, &name, &is_dir)) {
                if (!is_dir) { free(name); continue; }
                int matched = 0;
                static const char* jkws[] = {"java", "jdk", "jre", "jvm", "openjdk", "graalvm", NULL};
                for (int k = 0; jkws[k]; k++) {
                    if (strstr(name, jkws[k])) { matched = 1; break; }
                }
                if (matched) {
                    char* full = jmr_path_join(drives[i], name);
                    if (full) {
                        bfs_search_root(full, &results, &count, &capacity, 4);
                        free(full);
                    }
                }
                free(name);
            }
            jmr_dir_close(iter);
        }
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_microsoft_store(jmr_java_info*** out) {
    char buf[1024];
    if (!jmr_get_env("LOCALAPPDATA", buf, sizeof(buf))) return 0;

    char* base = jmr_path_join(buf, "Packages");
    if (!base) return 0;

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(base); return 0; }

    jmr_dir_iter* iter = jmr_dir_open(base);
    if (!iter) { free(base); free(results); return 0; }

    char* name;
    int is_dir;
    while (jmr_dir_next(iter, &name, &is_dir)) {
        if (is_dir && strstr(name, "Microsoft.4297127D64EC6")) {
            char* lc = jmr_path_join(base, name);
            if (lc) {
                char* lcc = jmr_path_join(lc, "LocalCache");
                free(lc);
                if (lcc) {
                    char* local = jmr_path_join(lcc, "Local");
                    free(lcc);
                    if (local) {
                        char* runtime = jmr_path_join(local, "runtime");
                        free(local);
                        if (runtime) {
                            bfs_search_root(runtime, &results, &count, &capacity, 4);
                            free(runtime);
                        }
                    }
                }
            }
        }
        free(name);
    }
    jmr_dir_close(iter);

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    free(base);
    return count;
}

int jmr_search_where(jmr_java_info*** out) {
    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) return 0;

    FILE* f = _popen("where java 2>nul", "r");
    if (!f) { free(results); return 0; }

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
        if (len > 0 && jmr_path_exists(line)) {
            add_result(&results, &count, &capacity, line);
        }
    }
    _pclose(f);

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    return count;
}

int jmr_search_chocolatey(jmr_java_info*** out) {
    char buf[1024];
    if (!jmr_get_env("PROGRAMDATA", buf, sizeof(buf))) return 0;

    char* choco = jmr_path_join(buf, "chocolatey");
    if (!choco) return 0;
    char* lib = jmr_path_join(choco, "lib");
    free(choco);
    if (!lib) return 0;

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(lib); return 0; }

    jmr_dir_iter* iter = jmr_dir_open(lib);
    if (iter) {
        char* name;
        int is_dir;
        while (jmr_dir_next(iter, &name, &is_dir)) {
            if (is_dir && strstr(name, "openjdk")) {
                char* full = jmr_path_join(lib, name);
                if (full) {
                    bfs_search_root(full, &results, &count, &capacity, 3);
                    free(full);
                }
            }
            free(name);
        }
        jmr_dir_close(iter);
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    free(lib);
    return count;
}

int jmr_search_scoop(jmr_java_info*** out) {
    char buf[1024];
    if (!jmr_get_env("USERPROFILE", buf, sizeof(buf))) return 0;

    char* scoop = jmr_path_join(buf, "scoop");
    if (!scoop) return 0;
    char* apps = jmr_path_join(scoop, "apps");
    free(scoop);
    if (!apps) return 0;

    int capacity = 32;
    int count = 0;
    jmr_java_info** results = (jmr_java_info**)calloc(capacity, sizeof(jmr_java_info*));
    if (!results) { free(apps); return 0; }

    jmr_dir_iter* iter = jmr_dir_open(apps);
    if (iter) {
        char* name;
        int is_dir;
        while (jmr_dir_next(iter, &name, &is_dir)) {
            if (is_dir && strstr(name, "openjdk")) {
                char* full = jmr_path_join(apps, name);
                if (full) {
                    bfs_search_root(full, &results, &count, &capacity, 3);
                    free(full);
                }
            }
            free(name);
        }
        jmr_dir_close(iter);
    }

    results[count] = NULL;
    if (out) *out = results; else jmr_java_info_array_free(results);
    free(apps);
    return count;
}

#ifdef JAVAMGR_EVERYTHING
int jmr_search_everything(jmr_java_info*** out) {
    (void)out;
    return 0;
}
#endif

int jmr_search_jetbrains(jmr_java_info*** out) {
    char buf[1024];
    if (!jmr_get_env("APPDATA", buf, sizeof(buf))) return 0;

    char* jetbrains = jmr_path_join(buf, "JetBrains");
    if (!jetbrains) return 0;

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
                            bfs_search_root(jbr, &results, &count, &capacity, 3);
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

#endif
