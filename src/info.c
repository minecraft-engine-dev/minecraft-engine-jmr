#include "../include/javamgr/info.h"
#include "../include/javamgr/version.h"
#include "internal.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#ifdef _WIN32
#include <io.h>
#endif

static const char* UNKNOWN = "UNKNOWN";

jmr_java_info* jmr_java_info_new(const char* path) {
    if (!path || !jmr_path_exists(path)) return NULL;

    char* canon = jmr_path_canonical(path);
    if (!canon) return NULL;

    jmr_java_info* info = (jmr_java_info*)calloc(1, sizeof(jmr_java_info));
    if (!info) { free(canon); return NULL; }

    info->name = jmr_strdup(UNKNOWN);
    info->version = jmr_strdup(UNKNOWN);
    info->vendor = jmr_strdup(UNKNOWN);
    info->architecture = jmr_strdup(UNKNOWN);
    info->path = jmr_strdup(canon);
    info->java_home = NULL;
    info->is_jdk = 0;
    info->capabilities = NULL;
    info->capabilities_count = 0;

    int is_file = jmr_path_is_file(canon);
    int is_exe = is_file && jmr_is_executable(canon);

    if (is_exe) {
        char home_buf[1024];
        if (jmr_find_java_home_from_exe(canon, home_buf, sizeof(home_buf))) {
            info->java_home = jmr_strdup(home_buf);
        } else {
            jmr_java_info_free(info); free(canon);
            return NULL;
        }
    } else if (jmr_path_is_dir(canon)) {
        info->java_home = jmr_strdup(canon);
    } else {
        jmr_java_info_free(info); free(canon);
        return NULL;
    }

    jmr_read_release(info->java_home, info);
    char* java_exe = jmr_path_join(info->java_home, "bin");
    if (java_exe) {
        char* exe_name = jmr_path_join(java_exe, "java");
        free(java_exe);
        if (exe_name) {
#ifdef _WIN32
            char* tmp = (char*)realloc(exe_name, strlen(exe_name) + 5);
            if (tmp) { strcat(tmp, ".exe"); exe_name = tmp; }
#endif
            if (jmr_path_exists(exe_name)) {
                jmr_read_version(exe_name, info);
            }
            free(exe_name);
        }
    }

    info->is_jdk = jmr_detect_jdk(info->java_home, &info->capabilities, &info->capabilities_count);

    free(canon);
    return info;
}

int jmr_read_release(const char* java_home, jmr_java_info* info) {
    if (!java_home || !info) return 0;

    char* release_path = jmr_path_join(java_home, "release");
    if (!release_path) return 0;

    FILE* f = fopen(release_path, "r");
    if (!f) { free(release_path); return 0; }

    char line[4096];
    while (fgets(line, sizeof(line), f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;

        *eq = '\0';
        char* key = line;
        while (*key && isspace((unsigned char)*key)) key++;
        char* end = key + strlen(key) - 1;
        while (end > key && isspace((unsigned char)*end)) { *end = '\0'; end--; }

        char* val = eq + 1;
        while (*val && isspace((unsigned char)*val)) val++;
        size_t vlen = strlen(val);
        while (vlen > 0 && (isspace((unsigned char)val[vlen-1]) || val[vlen-1] == '"')) vlen--;
        val[vlen] = '\0';
        if (val[0] == '"') { val++; vlen--; val[vlen] = '\0'; }

        if (strcmp(key, "IMPLEMENTOR") == 0) {
            if (info->name) { char* tmp = jmr_strdup(val); if (tmp) { free(info->name); info->name = tmp; } }
            if (info->vendor) { char* tmp = jmr_strdup(val); if (tmp) { free(info->vendor); info->vendor = tmp; } }
        } else if (strcmp(key, "JAVA_VERSION") == 0) {
            char* tmp = jmr_strdup(val);
            if (tmp) { free(info->version); info->version = tmp; }
        } else if (strcmp(key, "OS_ARCH") == 0) {
            char* tmp = jmr_strdup(val);
            if (tmp) { free(info->architecture); info->architecture = tmp; }
        }
    }

    fclose(f);
    free(release_path);
    return 1;
}

int jmr_read_version(const char* java_exe, jmr_java_info* info) {
    if (!java_exe || !info || !jmr_path_exists(java_exe)) return 0;

    char stderr_buf[8192] = {0};

#ifdef _WIN32
    char cmd[8192];
    snprintf(cmd, sizeof(cmd), "\"%s\" -version 2>&1", java_exe);
    FILE* f = _popen(cmd, "r");
#else
    char cmd[8192];
    snprintf(cmd, sizeof(cmd), "\"%s\" -version 2>&1", java_exe);
    FILE* f = popen(cmd, "r");
#endif
    if (!f) return 0;

    size_t total = fread(stderr_buf, 1, sizeof(stderr_buf) - 1, f);
    stderr_buf[total] = '\0';

#ifdef _WIN32
    _pclose(f);
#else
    pclose(f);
#endif

    const char* stderr_output = stderr_buf;
    if (!stderr_output || !*stderr_output) return 0;

    // Parse lines to extract version, architecture, and Runtime Environment vendor
    char runtime_vendor[128] = "";
    const char* p = stderr_output;
    while (*p) {
        const char* line_start = p;
        while (*p && *p != '\n') p++;
        int line_len = (int)(p - line_start);
        if (line_len > 0) {
            char* line = (char*)malloc(line_len + 1);
            if (line) {
                memcpy(line, line_start, line_len);
                line[line_len] = '\0';

                if (strstr(line, " version ") && strchr(line, '"')) {
                    const char* q = strchr(line, '"');
                    if (q) {
                        q++;
                        const char* end = strchr(q, '"');
                        if (end) {
                            int vlen = (int)(end - q);
                            char ver_str[256];
                            if (vlen < (int)sizeof(ver_str)) {
                                memcpy(ver_str, q, vlen);
                                ver_str[vlen] = '\0';
                                if (info->version && strcmp(info->version, UNKNOWN) == 0) {
                                    free(info->version);
                                    info->version = jmr_strdup(ver_str);
                                }
                                info->parsed = jmr_java_version_parse(ver_str);
                            }
                        }
                    }
                }

                if (runtime_vendor[0] == '\0' && strstr(line, "Runtime Environment")) {
                    const char* rt = strstr(line, "Runtime Environment");
                    rt += strlen("Runtime Environment");
                    while (*rt == ' ' || *rt == '\t') rt++;
                    const char* vend_end = rt;
                    while (*vend_end && *vend_end != ' ' && *vend_end != '-' && *vend_end != '(') vend_end++;
                    int vlen = (int)(vend_end - rt);
                    if (vlen > 0 && vlen < 127) {
                        memcpy(runtime_vendor, rt, vlen);
                        runtime_vendor[vlen] = '\0';
                    }
                }

                if (strstr(line, "VM") && strstr(line, "Bit")) {
                    if (strstr(line, "64-Bit")) {
                        if (info->architecture && strcmp(info->architecture, UNKNOWN) == 0) {
                            free(info->architecture);
                            info->architecture = jmr_strdup("64-Bit");
                        }
                    } else if (strstr(line, "32-Bit")) {
                        if (info->architecture && strcmp(info->architecture, UNKNOWN) == 0) {
                            free(info->architecture);
                            info->architecture = jmr_strdup("32-Bit");
                        }
                    }
                }

                free(line);
            }
        }
        if (*p) p++;
    }

    // Determine vendor: first line "openjdk"/"java" takes priority over Runtime Environment
    const char* fline = stderr_output;
    const char* fend = strchr(fline, '\n');
    int flen = fend ? (int)(fend - fline) : (int)strlen(fline);
    const char* ver_vendor = NULL;
    if (flen > 0 && flen < 256) {
        char first_line[256];
        memcpy(first_line, fline, flen);
        first_line[flen] = '\0';
        if (strstr(first_line, "openjdk")) {
            ver_vendor = "OpenJDK";
        } else if (strstr(first_line, "java") && !strstr(first_line, "javac")) {
            ver_vendor = "Oracle";
        }
    }
    // Fall back to Runtime Environment vendor if first line didn't give a clear answer
    if (ver_vendor == NULL && runtime_vendor[0] != '\0') {
        ver_vendor = runtime_vendor;
    }

    // Apply to info (only if UNKNOWN — release file takes priority)
    if (ver_vendor) {
        if (info->vendor && strcmp(info->vendor, UNKNOWN) == 0) {
            free(info->vendor);
            info->vendor = jmr_strdup(ver_vendor);
        }
        if (info->name && strcmp(info->name, UNKNOWN) == 0) {
            free(info->name);
            info->name = jmr_strdup(ver_vendor);
        }
    }

    return 1;
}

int jmr_detect_jdk(const char* java_home, char*** capabilities, int* count) {
    if (!java_home) return 0;

    static const char* jdk_tools[] = {
        "javac", "javadoc", "jar", "jlink", "jshell", "jcmd",
        "jconsole", "jvisualvm", "jps", "jstat", "jmap", "jstack"
    };
    static const int num_tools = sizeof(jdk_tools) / sizeof(jdk_tools[0]);

    char* bin_path = jmr_path_join(java_home, "bin");
    if (!bin_path) return 0;

    int found_javac = 0;
    char** caps = NULL;
    int caps_count = 0;

    for (int i = 0; i < num_tools; i++) {
        char* tool_path = jmr_path_join(bin_path, jdk_tools[i]);
        if (!tool_path) continue;
#ifdef _WIN32
        char* tmp = (char*)realloc(tool_path, strlen(tool_path) + 5);
        if (tmp) { strcat(tmp, ".exe"); tool_path = tmp; }
#endif
        if (jmr_path_exists(tool_path) && jmr_is_executable(tool_path)) {
            if (i == 0) found_javac = 1;
            char** newcaps = (char**)realloc(caps, (caps_count + 1) * sizeof(char*));
            if (newcaps) {
                caps = newcaps;
                caps[caps_count++] = jmr_strdup(jdk_tools[i]);
            }
        }
        free(tool_path);
    }

    free(bin_path);

    if (capabilities) *capabilities = caps;
    if (count) *count = caps_count;

    return found_javac;
}

const char* jmr_java_info_get_name(const jmr_java_info* info) {
    return info ? info->name : NULL;
}

const char* jmr_java_info_get_version(const jmr_java_info* info) {
    return info ? info->version : NULL;
}

const char* jmr_java_info_get_path(const jmr_java_info* info) {
    return info ? info->path : NULL;
}

const char* jmr_java_info_get_vendor(const jmr_java_info* info) {
    return info ? info->vendor : NULL;
}

const char* jmr_java_info_get_architecture(const jmr_java_info* info) {
    return info ? info->architecture : NULL;
}

const char* jmr_java_info_get_homepath(const jmr_java_info* info) {
    return info ? info->java_home : NULL;
}

const jmr_java_version* jmr_java_info_get_parsed_version(const jmr_java_info* info) {
    return info ? &info->parsed : NULL;
}

int jmr_java_info_is_jdk(const jmr_java_info* info) {
    return info ? info->is_jdk : 0;
}

const char* const* jmr_java_info_get_capabilities(const jmr_java_info* info) {
    if (!info || !info->capabilities) return NULL;
    return (const char* const*)info->capabilities;
}

int jmr_java_info_matches_version(const jmr_java_info* info, const char* req) {
    if (!info || !req) return 0;
    return jmr_java_version_matches(&info->parsed, req);
}

static const char* jmr_java_execute_impl(const jmr_java_info* info, const char* args, int mode) {
    if (!info || !args) return jmr_err_string("Invalid arguments", NULL);

    const char* java_home = info->java_home;
    if (!java_home) return jmr_err_string("Java home not available", NULL);

    char* java_exe = jmr_path_join(java_home, "bin");
    if (!java_exe) return jmr_err_string("Memory error", NULL);
    char* exe_name = jmr_path_join(java_exe, "java");
    free(java_exe);
    if (!exe_name) return jmr_err_string("Memory error", NULL);
#ifdef _WIN32
    char* tmp2 = (char*)realloc(exe_name, strlen(exe_name) + 5);
    if (tmp2) { strcat(tmp2, ".exe"); exe_name = tmp2; }
#endif

    char cmd[16384];
    snprintf(cmd, sizeof(cmd), "\"%s\" %s", exe_name, args);

    int redirect_type = 0;
    if (mode == 1) redirect_type = 1;
    else if (mode == 2) redirect_type = 2;

    int ret;
#ifdef _WIN32
    if (redirect_type == 1) {
        char redir[16384];
        snprintf(redir, sizeof(redir), "\"%s\" %s > \"%s.tmp\"", exe_name, args, exe_name);
        ret = system(redir);
    } else if (redirect_type == 2) {
        char redir[16384];
        snprintf(redir, sizeof(redir), "\"%s\" %s 2> \"%s.tmp\"", exe_name, args, exe_name);
        ret = system(redir);
    } else {
        ret = system(cmd);
    }
#else
    if (redirect_type == 1) {
        char redir[16384];
        snprintf(redir, sizeof(redir), "\"%s\" %s > /tmp/jmr_java_out.tmp", exe_name, args);
        ret = system(redir);
    } else if (redirect_type == 2) {
        char redir[16384];
        snprintf(redir, sizeof(redir), "\"%s\" %s 2> /tmp/jmr_java_err.tmp", exe_name, args);
        ret = system(redir);
    } else {
        ret = system(cmd);
    }
#endif

    free(exe_name);

    if (ret != 0) {
        char buf[128];
        snprintf(buf, sizeof(buf), "Process exited with code %d", ret);
        return jmr_err_string("%s", buf);
    }

    return NULL;
}

const char* jmr_java_info_execute(const jmr_java_info* info, const char* args) {
    return jmr_java_execute_impl(info, args, 0);
}

const char* jmr_java_info_execute_with_output(const jmr_java_info* info, const char* args) {
    return jmr_java_execute_impl(info, args, 1);
}

const char* jmr_java_info_execute_with_error(const jmr_java_info* info, const char* args) {
    return jmr_java_execute_impl(info, args, 2);
}

int jmr_java_info_get_array_len(jmr_java_info** array) {
    if (!array) return 0;
    int len = 0;
    while (array[len]) len++;
    return len;
}

void jmr_java_info_free(jmr_java_info* info) {
    if (!info) return;
    free(info->name);
    free(info->version);
    free(info->path);
    free(info->vendor);
    free(info->architecture);
    free(info->java_home);
    if (info->capabilities) {
        for (int i = 0; i < info->capabilities_count; i++)
            free(info->capabilities[i]);
        free(info->capabilities);
    }
    free(info);
}

void jmr_java_info_array_free(jmr_java_info** array) {
    if (!array) return;
    for (int i = 0; array[i]; i++)
        jmr_java_info_free(array[i]);
    free(array);
}
