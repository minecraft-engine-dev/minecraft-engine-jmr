#ifndef JAVAMGR_PLATFORM_H
#define JAVAMGR_PLATFORM_H

#include <stddef.h>
#include "../include/javamgr/common.h"
#include "../include/javamgr/info.h"

int jmr_platform_init(void);
void jmr_platform_cleanup(void);

int jmr_path_exists(const char* path);
int jmr_path_is_file(const char* path);
int jmr_path_is_dir(const char* path);
int jmr_is_executable(const char* path);
char* jmr_path_join(const char* a, const char* b);
char* jmr_path_canonical(const char* path);

typedef struct jmr_dir_iter jmr_dir_iter;
jmr_dir_iter* jmr_dir_open(const char* path);
int jmr_dir_next(jmr_dir_iter* iter, char** name, int* is_dir);
void jmr_dir_close(jmr_dir_iter* iter);

int jmr_get_env(const char* key, char* buf, size_t bufsz);
char jmr_path_sep(void);
char jmr_list_sep(void);
int jmr_fixed_drives(char drives[26][4], int max);

int jmr_find_java_home_from_exe(const char* exe_path, char* buf, size_t bufsz);

typedef struct jmr_process jmr_process;
typedef int (*jmr_process_on_line)(const char* line, void* userdata);

jmr_process* jmr_process_spawn(const char* exe, char* const argv[], int capture_stdout, int capture_stderr);
int jmr_process_wait(jmr_process* proc, unsigned long timeout_ms);
int jmr_process_read_stdout(jmr_process* proc, jmr_process_on_line cb, void* userdata);
int jmr_process_read_stderr(jmr_process* proc, jmr_process_on_line cb, void* userdata);
int jmr_process_exit_code(jmr_process* proc);
void jmr_process_free(jmr_process* proc);

jmr_process* jmr_process_spawn_redirect(const char* exe, char* const argv[],
    const char* stdout_path, int stdout_append,
    const char* stderr_path, int stderr_append,
    const char* stdin_path,
    const char* workdir,
    char* const envp[]);

#endif
