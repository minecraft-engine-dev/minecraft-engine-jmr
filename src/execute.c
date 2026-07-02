#include "../include/javamgr/execute.h"
#include "internal.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct jmr_java_redirect {
    char* output_path;
    int output_append;
    char* error_path;
    int error_append;
    char* input_path;
};

struct jmr_java_runner {
    const jmr_java_info* java;
    char* jar;
    char* main_class;
    char** classpath;
    int classpath_count;
    char* module_path;
    char** add_opens;
    int add_opens_count;
    char** add_exports;
    int add_exports_count;
    char** system_properties;
    int system_properties_count;
    char* min_memory;
    char* max_memory;
    char** env_vars;
    int env_vars_count;
    char* workdir;
    unsigned long timeout_ms;
    jmr_java_redirect* redirect;
    char** args;
    int args_count;
};

jmr_java_redirect* jmr_java_redirect_new(void) {
    return (jmr_java_redirect*)calloc(1, sizeof(jmr_java_redirect));
}

void jmr_java_redirect_free(jmr_java_redirect* redirect) {
    if (!redirect) return;
    free(redirect->output_path);
    free(redirect->error_path);
    free(redirect->input_path);
    free(redirect);
}

jmr_java_redirect* jmr_java_redirect_set_output(jmr_java_redirect* redirect, const char* path) {
    if (!redirect || !path) return redirect;
    free(redirect->output_path);
    redirect->output_path = jmr_strdup(path);
    redirect->output_append = 0;
    return redirect;
}

jmr_java_redirect* jmr_java_redirect_set_output_append(jmr_java_redirect* redirect, const char* path) {
    if (!redirect || !path) return redirect;
    free(redirect->output_path);
    redirect->output_path = jmr_strdup(path);
    redirect->output_append = 1;
    return redirect;
}

jmr_java_redirect* jmr_java_redirect_set_error(jmr_java_redirect* redirect, const char* path) {
    if (!redirect || !path) return redirect;
    free(redirect->error_path);
    redirect->error_path = jmr_strdup(path);
    redirect->error_append = 0;
    return redirect;
}

jmr_java_redirect* jmr_java_redirect_set_error_append(jmr_java_redirect* redirect, const char* path) {
    if (!redirect || !path) return redirect;
    free(redirect->error_path);
    redirect->error_path = jmr_strdup(path);
    redirect->error_append = 1;
    return redirect;
}

jmr_java_redirect* jmr_java_redirect_set_input(jmr_java_redirect* redirect, const char* path) {
    if (!redirect || !path) return redirect;
    free(redirect->input_path);
    redirect->input_path = jmr_strdup(path);
    return redirect;
}

jmr_java_runner* jmr_java_runner_new(void) {
    return (jmr_java_runner*)calloc(1, sizeof(jmr_java_runner));
}

void jmr_java_runner_free(jmr_java_runner* runner) {
    if (!runner) return;
    free(runner->jar);
    free(runner->main_class);
    free(runner->module_path);
    free(runner->min_memory);
    free(runner->max_memory);
    free(runner->workdir);
    if (runner->classpath) {
        for (int i = 0; i < runner->classpath_count; i++) free(runner->classpath[i]);
        free(runner->classpath);
    }
    if (runner->add_opens) {
        for (int i = 0; i < runner->add_opens_count; i++) free(runner->add_opens[i]);
        free(runner->add_opens);
    }
    if (runner->add_exports) {
        for (int i = 0; i < runner->add_exports_count; i++) free(runner->add_exports[i]);
        free(runner->add_exports);
    }
    if (runner->system_properties) {
        for (int i = 0; i < runner->system_properties_count; i++) free(runner->system_properties[i]);
        free(runner->system_properties);
    }
    if (runner->env_vars) {
        for (int i = 0; i < runner->env_vars_count; i++) free(runner->env_vars[i]);
        free(runner->env_vars);
    }
    if (runner->args) {
        for (int i = 0; i < runner->args_count; i++) free(runner->args[i]);
        free(runner->args);
    }
    if (runner->redirect) jmr_java_redirect_free(runner->redirect);
    free(runner);
}

jmr_java_runner* jmr_java_runner_set_java(jmr_java_runner* runner, const jmr_java_info* java) {
    if (!runner) return NULL;
    runner->java = java;
    return runner;
}

jmr_java_runner* jmr_java_runner_set_jar(jmr_java_runner* runner, const char* jar) {
    if (!runner) return NULL;
    free(runner->jar);
    runner->jar = jar ? jmr_strdup(jar) : NULL;
    return runner;
}

jmr_java_runner* jmr_java_runner_set_main_class(jmr_java_runner* runner, const char* cls) {
    if (!runner) return NULL;
    free(runner->main_class);
    runner->main_class = cls ? jmr_strdup(cls) : NULL;
    return runner;
}

jmr_java_runner* jmr_java_runner_add_classpath(jmr_java_runner* runner, const char* path) {
    if (!runner || !path) return runner;
    char** newcp = (char**)realloc(runner->classpath, (runner->classpath_count + 1) * sizeof(char*));
    if (!newcp) return runner;
    runner->classpath = newcp;
    runner->classpath[runner->classpath_count++] = jmr_strdup(path);
    return runner;
}

jmr_java_runner* jmr_java_runner_set_module_path(jmr_java_runner* runner, const char* path) {
    if (!runner) return NULL;
    free(runner->module_path);
    runner->module_path = path ? jmr_strdup(path) : NULL;
    return runner;
}

jmr_java_runner* jmr_java_runner_add_opens(jmr_java_runner* runner, const char* module, const char* pkg, const char* target) {
    if (!runner || !module || !pkg) return runner;
    char* val = (char*)malloc(strlen(module) + strlen(pkg) + strlen(target ? target : "") + 4);
    if (!val) return runner;
    if (target) sprintf(val, "%s/%s=%s", module, pkg, target);
    else sprintf(val, "%s/%s=ALL-UNNAMED", module, pkg);

    char** newarr = (char**)realloc(runner->add_opens, (runner->add_opens_count + 1) * sizeof(char*));
    if (!newarr) { free(val); return runner; }
    runner->add_opens = newarr;
    runner->add_opens[runner->add_opens_count++] = val;
    return runner;
}

jmr_java_runner* jmr_java_runner_add_exports(jmr_java_runner* runner, const char* module, const char* pkg, const char* target) {
    if (!runner || !module || !pkg) return runner;
    char* val = (char*)malloc(strlen(module) + strlen(pkg) + strlen(target ? target : "") + 4);
    if (!val) return runner;
    if (target) sprintf(val, "%s/%s=%s", module, pkg, target);
    else sprintf(val, "%s/%s=ALL-UNNAMED", module, pkg);

    char** newarr = (char**)realloc(runner->add_exports, (runner->add_exports_count + 1) * sizeof(char*));
    if (!newarr) { free(val); return runner; }
    runner->add_exports = newarr;
    runner->add_exports[runner->add_exports_count++] = val;
    return runner;
}

jmr_java_runner* jmr_java_runner_set_system_property(jmr_java_runner* runner, const char* key, const char* val) {
    if (!runner || !key || !val) return runner;
    size_t total = strlen(key) + strlen(val) + 3;
    char* prop = (char*)malloc(total);
    if (!prop) return runner;
    snprintf(prop, total, "-D%s=%s", key, val);

    char** newarr = (char**)realloc(runner->system_properties, (runner->system_properties_count + 1) * sizeof(char*));
    if (!newarr) { free(prop); return runner; }
    runner->system_properties = newarr;
    runner->system_properties[runner->system_properties_count++] = prop;
    return runner;
}

static char* format_memory(size_t bytes) {
    char buf[32];
    const size_t MB = 1024 * 1024;
    const size_t GB = MB * 1024;

    if (bytes % GB == 0) snprintf(buf, sizeof(buf), "%zug", bytes / GB);
    else if (bytes % MB == 0) snprintf(buf, sizeof(buf), "%zum", bytes / MB);
    else {
        size_t mb = (bytes + MB / 2) / MB;
        if (mb == 0) mb = 1;
        snprintf(buf, sizeof(buf), "%zum", mb);
    }
    return jmr_strdup(buf);
}

jmr_java_runner* jmr_java_runner_set_min_memory(jmr_java_runner* runner, size_t bytes) {
    if (!runner) return NULL;
    free(runner->min_memory);
    runner->min_memory = format_memory(bytes);
    return runner;
}

jmr_java_runner* jmr_java_runner_set_max_memory(jmr_java_runner* runner, size_t bytes) {
    if (!runner) return NULL;
    free(runner->max_memory);
    runner->max_memory = format_memory(bytes);
    return runner;
}

jmr_java_runner* jmr_java_runner_set_env(jmr_java_runner* runner, const char* key, const char* val) {
    if (!runner || !key || !val) return runner;
    size_t total = strlen(key) + strlen(val) + 2;
    char* env = (char*)malloc(total);
    if (!env) return runner;
    snprintf(env, total, "%s=%s", key, val);

    char** newarr = (char**)realloc(runner->env_vars, (runner->env_vars_count + 1) * sizeof(char*));
    if (!newarr) { free(env); return runner; }
    runner->env_vars = newarr;
    runner->env_vars[runner->env_vars_count++] = env;
    return runner;
}

jmr_java_runner* jmr_java_runner_set_workdir(jmr_java_runner* runner, const char* path) {
    if (!runner) return NULL;
    free(runner->workdir);
    runner->workdir = path ? jmr_strdup(path) : NULL;
    return runner;
}

jmr_java_runner* jmr_java_runner_set_timeout(jmr_java_runner* runner, unsigned long timeout_ms) {
    if (!runner) return NULL;
    runner->timeout_ms = timeout_ms;
    return runner;
}

jmr_java_runner* jmr_java_runner_set_redirect(jmr_java_runner* runner, jmr_java_redirect* redirect) {
    if (!runner) return NULL;
    if (runner->redirect) jmr_java_redirect_free(runner->redirect);
    runner->redirect = redirect;
    return runner;
}

jmr_java_runner* jmr_java_runner_add_arg(jmr_java_runner* runner, const char* arg) {
    if (!runner || !arg) return runner;
    char** newargs = (char**)realloc(runner->args, (runner->args_count + 1) * sizeof(char*));
    if (!newargs) return runner;
    runner->args = newargs;
    runner->args[runner->args_count++] = jmr_strdup(arg);
    return runner;
}

const char* jmr_java_runner_execute(jmr_java_runner* runner) {
    if (!runner) return jmr_err_string("Runner is NULL", NULL);
    if (!runner->java) return jmr_err_string("Java installation not set", NULL);

    const char* java_home = jmr_java_info_get_homepath(runner->java);
    if (!java_home) return jmr_err_string("Java home not available", NULL);

    char* java_exe = jmr_path_join(java_home, "bin");
    if (!java_exe) return jmr_err_string("Memory error", NULL);
    char* exe_name = jmr_path_join(java_exe, "java");
    free(java_exe);
    if (!exe_name) return jmr_err_string("Memory error", NULL);
#ifdef _WIN32
    char* tmp = (char*)realloc(exe_name, strlen(exe_name) + 5);
    if (tmp) { strcat(tmp, ".exe"); exe_name = tmp; }
#endif

    int arg_capacity = 256;
    int arg_count = 0;
    char** argv = (char**)calloc(arg_capacity, sizeof(char*));
    if (!argv) { free(exe_name); return jmr_err_string("Memory error", NULL); }

    argv[arg_count++] = exe_name;

    if (runner->min_memory) {
        char* m = (char*)malloc(strlen(runner->min_memory) + 5);
        if (m) { sprintf(m, "-Xms%s", runner->min_memory); argv[arg_count++] = m; }
    }
    if (runner->max_memory) {
        char* m = (char*)malloc(strlen(runner->max_memory) + 5);
        if (m) { sprintf(m, "-Xmx%s", runner->max_memory); argv[arg_count++] = m; }
    }

    if (runner->classpath_count > 0) {
        char* cp = NULL;
        size_t cp_len = 0;
        for (int i = 0; i < runner->classpath_count; i++) {
            if (i > 0) cp_len++; /* sep */
            cp_len += strlen(runner->classpath[i]);
        }
        cp = (char*)malloc(cp_len + 5);
        if (cp) {
            cp[0] = '\0';
            char sep = jmr_list_sep();
            for (int i = 0; i < runner->classpath_count; i++) {
                if (i > 0) { char s[2] = {sep, 0}; strcat(cp, s); }
                strcat(cp, runner->classpath[i]);
            }
            char* cp_arg = (char*)malloc(cp_len + 5);
            if (cp_arg) { sprintf(cp_arg, "-cp"); argv[arg_count++] = cp_arg; }
            argv[arg_count++] = cp;
        }
    }

    if (runner->module_path) {
        char* mp = (char*)malloc(strlen(runner->module_path) + 16);
        if (mp) { sprintf(mp, "--module-path=%s", runner->module_path); argv[arg_count++] = mp; }
    }

    for (int i = 0; i < runner->add_opens_count; i++) {
        char* ao = (char*)malloc(strlen(runner->add_opens[i]) + 14);
        if (ao) { sprintf(ao, "--add-opens=%s", runner->add_opens[i]); argv[arg_count++] = ao; }
    }

    for (int i = 0; i < runner->add_exports_count; i++) {
        char* ae = (char*)malloc(strlen(runner->add_exports[i]) + 15);
        if (ae) { sprintf(ae, "--add-exports=%s", runner->add_exports[i]); argv[arg_count++] = ae; }
    }

    for (int i = 0; i < runner->system_properties_count; i++) {
        argv[arg_count++] = runner->system_properties[i];
    }

    if (runner->jar) {
        char* jar_flag = jmr_strdup("-jar");
        if (jar_flag) argv[arg_count++] = jar_flag;
        argv[arg_count++] = runner->jar;
    } else if (runner->main_class) {
        argv[arg_count++] = runner->main_class;
    } else {
        free(argv);
        free(exe_name);
        return jmr_err_string("Neither JAR nor main class specified", NULL);
    }

    for (int i = 0; i < runner->args_count; i++) {
        argv[arg_count++] = runner->args[i];
    }
    argv[arg_count] = NULL;

    jmr_process* proc;
    if (runner->redirect) {
        proc = jmr_process_spawn_redirect(exe_name, argv,
            runner->redirect->output_path, runner->redirect->output_append,
            runner->redirect->error_path, runner->redirect->error_append,
            runner->redirect->input_path,
            runner->workdir,
            runner->env_vars_count > 0 ? runner->env_vars : NULL);
    } else {
        proc = jmr_process_spawn(exe_name, argv, 0, 0);
    }

    for (int i = 0; i < arg_count; i++) {
        int is_special = (argv[i] == exe_name) || (argv[i] == runner->jar)
                      || (argv[i] == runner->main_class);
        int is_arg = (i >= arg_count - runner->args_count);
        if (!is_special && !is_arg) {
            free(argv[i]);
        }
    }
    free(argv);

    if (!proc) return jmr_err_string("Failed to spawn java process", NULL);

    int finished = jmr_process_wait(proc, runner->timeout_ms);
    if (!finished) {
        jmr_process_free(proc);
        return jmr_err_string("Process timed out", NULL);
    }

    int code = jmr_process_exit_code(proc);
    jmr_process_free(proc);

    if (code != 0) {
        char buf[128];
        snprintf(buf, sizeof(buf), "Process exited with code %d", code);
        return jmr_err_string("%s", buf);
    }

    return NULL;
}
