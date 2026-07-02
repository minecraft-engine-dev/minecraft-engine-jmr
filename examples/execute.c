#include <javamgr/home.h>
#include <javamgr/info.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static jmr_java_info *java = NULL;

static void sys_free(void) {
    if (java != NULL)
        jmr_java_info_free(java);
}

static void sys_exit(int code) {
    sys_free();
    exit(code);
}

static void sys_err(const char *msg) {
    fprintf(stderr, "Error: %s\n", msg);
    sys_exit(1);
}

static void jmr_run_java_cmd(const char *java_home, const char *args) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "\"%s/bin/java\" %s", java_home, args);
    printf("Executing: %s\n", cmd);
    int ret = system(cmd);
    if (ret != 0) {
        fprintf(stderr, "Command failed with code %d\n", ret);
    }
}

int main() {
    java = jmr_get_javahome();
    if (java == NULL)
        sys_err("Cannot determine Java home.");

    const char *home = jmr_java_info_get_homepath(java);
    if (home == NULL || strlen(home) == 0)
        sys_err("Java home path is empty.");

    printf("Using Java home: %s\n\n", home);

    // 1. Execute `java -version`
    jmr_run_java_cmd(home, "-version");

    // 2. With output redirection
    jmr_run_java_cmd(home, "-jar examples/app.jar > out.log 2>&1");

    // 3. Redirect with error
    jmr_run_java_cmd(home, "-jar examples/error.jar 2> err.log");

    // 4. Memory parameters + redirection
    char cmd[2048];
    snprintf(cmd, sizeof(cmd),
             "\"%s/bin/java\" -Xms512m -Xmx2g -jar examples/myapp.jar "
             "--verbose < data.txt > out.log 2> err.log",
             home);
    printf("\nExecuting (with redirects): %s\n", cmd);
    int ret = system(cmd);
    if (ret != 0)
        fprintf(stderr, "Java runner command failed with code %d\n", ret);

    sys_exit(0);
    return 0;
}