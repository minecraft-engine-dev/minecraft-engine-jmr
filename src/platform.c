#include "platform.h"
#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
    #include <fileapi.h>
    #include <processenv.h>
#else
    #include <unistd.h>
    #include <sys/stat.h>
    #include <dirent.h>
    #include <sys/wait.h>
    #include <signal.h>
    #include <fcntl.h>
    #include <errno.h>
    #include <time.h>
#endif

int jmr_platform_init(void) { return 0; }
void jmr_platform_cleanup(void) {}

int jmr_path_exists(const char* path) {
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    return attr != INVALID_FILE_ATTRIBUTES;
#else
    struct stat st;
    return stat(path, &st) == 0;
#endif
}

int jmr_path_is_file(const char* path) {
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    return (attr != INVALID_FILE_ATTRIBUTES) && !(attr & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISREG(st.st_mode);
#endif
}

int jmr_path_is_dir(const char* path) {
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    return (attr != INVALID_FILE_ATTRIBUTES) && (attr & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISDIR(st.st_mode);
#endif
}

int jmr_is_executable(const char* path) {
#ifdef _WIN32
    const char* ext = strrchr(path, '.');
    if (ext && (strcasecmp(ext, ".exe") == 0 || strcasecmp(ext, ".bat") == 0 || strcasecmp(ext, ".cmd") == 0))
        return jmr_path_is_file(path);
    return 0;
#else
    return access(path, X_OK) == 0;
#endif
}

char* jmr_path_join(const char* a, const char* b) {
    if (!a || !b) return NULL;
    size_t la = strlen(a), lb = strlen(b);
    int need_sep = (la > 0 && a[la-1] != '/' && a[la-1] != '\\');
#ifdef _WIN32
    need_sep = need_sep && a[la-1] != ':';
#endif
    size_t total = la + (need_sep ? 1 : 0) + lb + 1;
    char* result = (char*)malloc(total);
    if (!result) return NULL;
    strcpy(result, a);
    if (need_sep) {
#ifdef _WIN32
        result[la] = '\\';
#else
        result[la] = '/';
#endif
        result[la+1] = '\0';
    }
    strcat(result, b);
    return result;
}

char* jmr_path_canonical(const char* path) {
    if (!path) return NULL;
#ifdef _WIN32
    char* full = (char*)malloc(MAX_PATH + 1);
    if (!full) return NULL;
    DWORD ret = GetFullPathNameA(path, MAX_PATH, full, NULL);
    if (ret == 0 || ret > MAX_PATH) { free(full); return jmr_strdup(path); }
    return full;
#else
    char* resolved = realpath(path, NULL);
    return resolved ? resolved : jmr_strdup(path);
#endif
}

struct jmr_dir_iter {
#ifdef _WIN32
    HANDLE hFind;
    WIN32_FIND_DATAA ffd;
    int first;
#else
    DIR* dir;
#endif
};

jmr_dir_iter* jmr_dir_open(const char* path) {
    jmr_dir_iter* iter = (jmr_dir_iter*)calloc(1, sizeof(jmr_dir_iter));
    if (!iter) return NULL;
#ifdef _WIN32
    char pattern[1024];
    snprintf(pattern, sizeof(pattern), "%s\\*", path);
    iter->hFind = FindFirstFileA(pattern, &iter->ffd);
    if (iter->hFind == INVALID_HANDLE_VALUE) { free(iter); return NULL; }
    iter->first = 1;
#else
    iter->dir = opendir(path);
    if (!iter->dir) { free(iter); return NULL; }
#endif
    return iter;
}

int jmr_dir_next(jmr_dir_iter* iter, char** name, int* is_dir) {
    if (!iter) return 0;
#ifdef _WIN32
    if (!iter->first) {
        if (!FindNextFileA(iter->hFind, &iter->ffd)) return 0;
    }
    iter->first = 0;
    if (strcmp(iter->ffd.cFileName, ".") == 0 || strcmp(iter->ffd.cFileName, "..") == 0)
        return jmr_dir_next(iter, name, is_dir);
    *name = jmr_strdup(iter->ffd.cFileName);
    *is_dir = (iter->ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
    return 1;
#else
    struct dirent* entry = readdir(iter->dir);
    if (!entry) return 0;
    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        return jmr_dir_next(iter, name, is_dir);
    *name = jmr_strdup(entry->d_name);
    *is_dir = (entry->d_type == DT_DIR);
    return 1;
#endif
}

void jmr_dir_close(jmr_dir_iter* iter) {
    if (!iter) return;
#ifdef _WIN32
    if (iter->hFind != INVALID_HANDLE_VALUE) FindClose(iter->hFind);
#else
    if (iter->dir) closedir(iter->dir);
#endif
    free(iter);
}

int jmr_get_env(const char* key, char* buf, size_t bufsz) {
    if (!key || !buf || bufsz == 0) return 0;
#ifdef _WIN32
    DWORD ret = GetEnvironmentVariableA(key, buf, (DWORD)bufsz);
    return (ret > 0 && ret < bufsz) ? 1 : 0;
#else
    const char* val = getenv(key);
    if (!val) return 0;
    strncpy(buf, val, bufsz - 1);
    buf[bufsz - 1] = '\0';
    return 1;
#endif
}

char jmr_path_sep(void) {
#ifdef _WIN32
    return '\\';
#else
    return '/';
#endif
}

char jmr_list_sep(void) {
#ifdef _WIN32
    return ';';
#else
    return ':';
#endif
}

int jmr_fixed_drives(char drives[26][4], int max) {
#ifdef _WIN32
    DWORD mask = GetLogicalDrives();
    int count = 0;
    for (char c = 'A'; c <= 'Z' && count < max; c++) {
        if (mask & 1) {
            drives[count][0] = c;
            drives[count][1] = ':';
            drives[count][2] = '\\';
            drives[count][3] = '\0';
            count++;
        }
        mask >>= 1;
    }
    return count;
#else
    (void)drives; (void)max;
    return 0;
#endif
}

int jmr_find_java_home_from_exe(const char* exe_path, char* buf, size_t bufsz) {
    char temp[1024];
    strncpy(temp, exe_path, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';

    char* last = strrchr(temp, jmr_path_sep());
    if (!last) return 0;
#ifdef _WIN32
    char* alt = strrchr(temp, '/');
    if (alt > last) last = alt;
#endif
    *last = '\0';

    while (1) {
        char* bin_java = jmr_path_join(temp, "bin");
        if (!bin_java) return 0;
        char* exe = jmr_path_join(bin_java, "java");
        free(bin_java);
        if (!exe) return 0;
#ifdef _WIN32
        char* exe2 = (char*)realloc(exe, strlen(exe) + 5);
        if (!exe2) { free(exe); return 0; }
        strcat(exe2, ".exe");
        exe = exe2;
#endif
        int found = jmr_is_executable(exe);
        free(exe);
        if (found) {
            strncpy(buf, temp, bufsz - 1);
            buf[bufsz - 1] = '\0';
            return 1;
        }

        char* prev = strrchr(temp, jmr_path_sep());
#ifdef _WIN32
        char* alt2 = strrchr(temp, '/');
        if (alt2 > prev) prev = alt2;
#endif
        if (!prev) return 0;
        *prev = '\0';
        if (strlen(temp) == 0 || (strlen(temp) == 2 && temp[1] == ':')) return 0;
    }
}

#ifdef _WIN32
struct jmr_process {
    HANDLE hProcess;
    HANDLE hThread;
    HANDLE hStdoutRd;
    HANDLE hStderrRd;
    DWORD exitCode;
    int finished;
};

static int create_process_with_pipes(const char* exe, char* const argv[],
    HANDLE* hProcess, HANDLE* hThread,
    HANDLE* hStdoutRd, HANDLE* hStderrRd,
    const char* stdout_path, int stdout_append,
    const char* stderr_path, int stderr_append,
    const char* stdin_path,
    const char* workdir,
    char* const envp[])
{
    (void)exe;
    HANDLE hStdoutW = NULL, hStderrW = NULL, hStdinR = NULL;
    SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };

    if (stdout_path) {
        hStdoutW = CreateFileA(stdout_path, GENERIC_WRITE, FILE_SHARE_READ, &sa,
            stdout_append ? OPEN_ALWAYS : CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, NULL);
        if (hStdoutW == INVALID_HANDLE_VALUE) return 0;
        if (stdout_append) SetFilePointer(hStdoutW, 0, NULL, FILE_END);
    } else {
        if (!CreatePipe(hStdoutRd, &hStdoutW, &sa, 0)) return 0;
        SetHandleInformation(hStdoutW, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    }

    if (stderr_path) {
        hStderrW = CreateFileA(stderr_path, GENERIC_WRITE, FILE_SHARE_READ, &sa,
            stderr_append ? OPEN_ALWAYS : CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, NULL);
        if (hStderrW == INVALID_HANDLE_VALUE) {
            if (!stdout_path) CloseHandle(hStdoutW);
            return 0;
        }
        if (stderr_append) SetFilePointer(hStderrW, 0, NULL, FILE_END);
    } else {
        if (!CreatePipe(hStderrRd, &hStderrW, &sa, 0)) {
            if (!stdout_path) CloseHandle(hStdoutW);
            return 0;
        }
        SetHandleInformation(hStderrW, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    }

    if (stdin_path) {
        hStdinR = CreateFileA(stdin_path, GENERIC_READ, FILE_SHARE_READ, &sa,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hStdinR == INVALID_HANDLE_VALUE) {
            if (!stdout_path) CloseHandle(hStdoutW);
            if (!stderr_path) CloseHandle(hStderrW);
            return 0;
        }
    }

    char cmdline[16384];
    cmdline[0] = '\0';
    for (int i = 0; argv[i]; i++) {
        if (i > 0) strcat(cmdline, " ");
        int has_space = strchr(argv[i], ' ') != NULL;
        if (has_space) strcat(cmdline, "\"");
        strcat(cmdline, argv[i]);
        if (has_space) strcat(cmdline, "\"");
    }

    PROCESS_INFORMATION pi;
    STARTUPINFOA si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hStdoutW;
    si.hStdError = hStderrW;
    si.hStdInput = hStdinR ? hStdinR : GetStdHandle(STD_INPUT_HANDLE);

    char* env_block = NULL;
    if (envp) {
        size_t total = 0;
        for (int i = 0; envp[i]; i++) total += strlen(envp[i]) + 1;
        env_block = (char*)calloc(total + 2, 1);
        if (env_block) {
            char* p = env_block;
            for (int i = 0; envp[i]; i++) {
                size_t len = strlen(envp[i]);
                memcpy(p, envp[i], len);
                p += len + 1;
            }
            *p = '\0';
        }
    }

    int ok = CreateProcessA(NULL, cmdline, NULL, NULL, TRUE,
        CREATE_NO_WINDOW, env_block, workdir, &si, &pi);
    free(env_block);
    CloseHandle(hStdoutW);
    CloseHandle(hStderrW);
    if (hStdinR) CloseHandle(hStdinR);

    if (ok) {
        *hProcess = pi.hProcess;
        *hThread = pi.hThread;
        return 1;
    }
    if (!stdout_path) CloseHandle(hStdoutRd);
    if (!stderr_path) CloseHandle(hStderrRd);
    return 0;
}

jmr_process* jmr_process_spawn(const char* exe, char* const argv[],
    int capture_stdout, int capture_stderr)
{
    (void)exe;
    jmr_process* proc = (jmr_process*)calloc(1, sizeof(jmr_process));
    if (!proc) return NULL;

    HANDLE hStdoutW = NULL, hStderrW = NULL;
    SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };

    if (capture_stdout && !CreatePipe(&proc->hStdoutRd, &hStdoutW, &sa, 0)) {
        free(proc); return NULL;
    }
    if (capture_stderr && !CreatePipe(&proc->hStderrRd, &hStderrW, &sa, 0)) {
        if (capture_stdout) { CloseHandle(proc->hStdoutRd); CloseHandle(hStdoutW); }
        free(proc); return NULL;
    }
    if (hStdoutW) SetHandleInformation(hStdoutW, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    if (hStderrW) SetHandleInformation(hStderrW, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);

    char cmdline[16384];
    cmdline[0] = '\0';
    for (int i = 0; argv[i]; i++) {
        if (i > 0) strcat(cmdline, " ");
        int has_space = strchr(argv[i], ' ') != NULL;
        if (has_space) strcat(cmdline, "\"");
        strcat(cmdline, argv[i]);
        if (has_space) strcat(cmdline, "\"");
    }

    STARTUPINFOA si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hStdoutW ? hStdoutW : GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = hStderrW ? hStderrW : GetStdHandle(STD_ERROR_HANDLE);
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi;
    if (!CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW,
        NULL, NULL, &si, &pi))
    {
        if (hStdoutW) CloseHandle(hStdoutW);
        if (hStderrW) CloseHandle(hStderrW);
        if (proc->hStdoutRd) CloseHandle(proc->hStdoutRd);
        if (proc->hStderrRd) CloseHandle(proc->hStderrRd);
        free(proc);
        return NULL;
    }

    if (hStdoutW) CloseHandle(hStdoutW);
    if (hStderrW) CloseHandle(hStderrW);
    proc->hProcess = pi.hProcess;
    proc->hThread = pi.hThread;
    return proc;
}

int jmr_process_wait(jmr_process* proc, unsigned long timeout_ms) {
    if (!proc || proc->finished) return 1;
    DWORD ret = WaitForSingleObject(proc->hProcess, timeout_ms ? timeout_ms : INFINITE);
    if (ret == WAIT_OBJECT_0) {
        GetExitCodeProcess(proc->hProcess, &proc->exitCode);
        proc->finished = 1;
        return 1;
    }
    return 0;
}

int jmr_process_read_stdout(jmr_process* proc, jmr_process_on_line cb, void* userdata) {
    if (!proc || !proc->hStdoutRd) return 0;
    char buf[4096];
    DWORD read;
    char line[4096];
    int line_pos = 0;
    while (ReadFile(proc->hStdoutRd, buf, sizeof(buf) - 1, &read, NULL) && read > 0) {
        for (DWORD i = 0; i < read; i++) {
            if (buf[i] == '\n' || line_pos >= (int)sizeof(line) - 1) {
                line[line_pos] = '\0';
                if (line_pos > 0) cb(line, userdata);
                line_pos = 0;
            } else if (buf[i] != '\r') {
                line[line_pos++] = buf[i];
            }
        }
    }
    if (line_pos > 0) { line[line_pos] = '\0'; cb(line, userdata); }
    return 1;
}

int jmr_process_read_stderr(jmr_process* proc, jmr_process_on_line cb, void* userdata) {
    if (!proc || !proc->hStderrRd) return 0;
    char buf[4096];
    DWORD read;
    char line[4096];
    int line_pos = 0;
    while (ReadFile(proc->hStderrRd, buf, sizeof(buf) - 1, &read, NULL) && read > 0) {
        for (DWORD i = 0; i < read; i++) {
            if (buf[i] == '\n' || line_pos >= (int)sizeof(line) - 1) {
                line[line_pos] = '\0';
                if (line_pos > 0) cb(line, userdata);
                line_pos = 0;
            } else if (buf[i] != '\r') {
                line[line_pos++] = buf[i];
            }
        }
    }
    if (line_pos > 0) { line[line_pos] = '\0'; cb(line, userdata); }
    return 1;
}

int jmr_process_exit_code(jmr_process* proc) {
    return proc ? (int)proc->exitCode : -1;
}

void jmr_process_free(jmr_process* proc) {
    if (!proc) return;
    if (proc->hProcess) CloseHandle(proc->hProcess);
    if (proc->hThread) CloseHandle(proc->hThread);
    if (proc->hStdoutRd) CloseHandle(proc->hStdoutRd);
    if (proc->hStderrRd) CloseHandle(proc->hStderrRd);
    free(proc);
}

jmr_process* jmr_process_spawn_redirect(const char* exe, char* const argv[],
    const char* stdout_path, int stdout_append,
    const char* stderr_path, int stderr_append,
    const char* stdin_path,
    const char* workdir,
    char* const envp[])
{
    jmr_process* proc = (jmr_process*)calloc(1, sizeof(jmr_process));
    if (!proc) return NULL;
    proc->hStdoutRd = NULL;
    proc->hStderrRd = NULL;

    HANDLE hProcess, hThread;
    if (!create_process_with_pipes(exe, argv, &hProcess, &hThread,
        stdout_path ? NULL : &proc->hStdoutRd,
        stderr_path ? NULL : &proc->hStderrRd,
        stdout_path, stdout_append,
        stderr_path, stderr_append,
        stdin_path, workdir, envp))
    {
        free(proc); return NULL;
    }
    proc->hProcess = hProcess;
    proc->hThread = hThread;
    return proc;
}

#else
struct jmr_process {
    pid_t pid;
    int stdout_fd;
    int stderr_fd;
    int exit_code;
    int finished;
};

jmr_process* jmr_process_spawn(const char* exe, char* const argv[],
    int capture_stdout, int capture_stderr)
{
    jmr_process* proc = (jmr_process*)calloc(1, sizeof(jmr_process));
    if (!proc) return NULL;

    int stdout_pipe[2] = {-1, -1};
    int stderr_pipe[2] = {-1, -1};

    if (capture_stdout && pipe(stdout_pipe) < 0) { free(proc); return NULL; }
    if (capture_stderr && pipe(stderr_pipe) < 0) {
        if (capture_stdout) { close(stdout_pipe[0]); close(stdout_pipe[1]); }
        free(proc); return NULL;
    }

    pid_t pid = fork();
    if (pid == 0) {
        if (capture_stdout) { dup2(stdout_pipe[1], STDOUT_FILENO); close(stdout_pipe[0]); close(stdout_pipe[1]); }
        if (capture_stderr) { dup2(stderr_pipe[1], STDERR_FILENO); close(stderr_pipe[0]); close(stderr_pipe[1]); }
        execvp(exe, argv);
        _exit(127);
    }
    if (pid < 0) {
        if (capture_stdout) { close(stdout_pipe[0]); close(stdout_pipe[1]); }
        if (capture_stderr) { close(stderr_pipe[0]); close(stderr_pipe[1]); }
        free(proc); return NULL;
    }

    if (capture_stdout) { close(stdout_pipe[1]); proc->stdout_fd = stdout_pipe[0]; }
    if (capture_stderr) { close(stderr_pipe[1]); proc->stderr_fd = stderr_pipe[0]; }
    proc->pid = pid;
    return proc;
}

int jmr_process_wait(jmr_process* proc, unsigned long timeout_ms) {
    if (!proc || proc->finished) return 1;
    if (timeout_ms == 0) {
        waitpid(proc->pid, &proc->exit_code, 0);
        proc->finished = 1;
        return 1;
    }
    int status;
    struct timespec ts = { timeout_ms / 1000, (timeout_ms % 1000) * 1000000L };
    while (1) {
        pid_t ret = waitpid(proc->pid, &status, WNOHANG);
        if (ret == proc->pid) {
            proc->exit_code = WEXITSTATUS(status);
            proc->finished = 1;
            return 1;
        }
        if (ret < 0) return 1;
        nanosleep(&ts, NULL);
        break;
    }
    return 0;
}

static int read_fd(int fd, jmr_process_on_line cb, void* userdata) {
    char buf[4096];
    char line[4096];
    int line_pos = 0;
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf) - 1)) > 0) {
        for (ssize_t i = 0; i < n; i++) {
            if (buf[i] == '\n' || line_pos >= (int)sizeof(line) - 1) {
                line[line_pos] = '\0';
                if (line_pos > 0) cb(line, userdata);
                line_pos = 0;
            } else if (buf[i] != '\r') {
                line[line_pos++] = buf[i];
            }
        }
    }
    if (line_pos > 0) { line[line_pos] = '\0'; cb(line, userdata); }
    return 1;
}

int jmr_process_read_stdout(jmr_process* proc, jmr_process_on_line cb, void* userdata) {
    if (!proc || proc->stdout_fd < 0) return 0;
    return read_fd(proc->stdout_fd, cb, userdata);
}

int jmr_process_read_stderr(jmr_process* proc, jmr_process_on_line cb, void* userdata) {
    if (!proc || proc->stderr_fd < 0) return 0;
    return read_fd(proc->stderr_fd, cb, userdata);
}

int jmr_process_exit_code(jmr_process* proc) {
    return proc ? proc->exit_code : -1;
}

void jmr_process_free(jmr_process* proc) {
    if (!proc) return;
    if (proc->stdout_fd >= 0) close(proc->stdout_fd);
    if (proc->stderr_fd >= 0) close(proc->stderr_fd);
    free(proc);
}

jmr_process* jmr_process_spawn_redirect(const char* exe, char* const argv[],
    const char* stdout_path, int stdout_append,
    const char* stderr_path, int stderr_append,
    const char* stdin_path,
    const char* workdir,
    char* const envp[])
{
    (void)stdout_path; (void)stdout_append;
    (void)stderr_path; (void)stderr_append;
    (void)stdin_path; (void)workdir; (void)envp;
    return jmr_process_spawn(exe, argv, 0, 0);
}
#endif
