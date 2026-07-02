#include <javamgr/info.h>
#include <javamgr/search.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static jmr_java_info **installations = NULL;

static int get_len(jmr_java_info **_installations) {
    int len = 0;
    while (_installations[len] != NULL)
        len++;
    return len;
}

static void print_java_info(int index, jmr_java_info *info) {
    printf("%d.\tName: \t\t%s\n", index,
           jmr_java_info_get_name(info));
    printf("\tVersion: \t%s\n",
           jmr_java_info_get_version(info));
    printf("\tPath: \t\t%s\n",
           jmr_java_info_get_path(info));
    printf("\tVendor: \t%s\n",
           jmr_java_info_get_vendor(info));
    printf("\tArchitecture: \t%s\n",
           jmr_java_info_get_architecture(info));
    printf("\tJava Home: \t%s\n",
           jmr_java_info_get_homepath(info));
    printf("---------------------------------------\n");
}

static void sys_free(void) {
    if (installations != NULL)
        jmr_java_info_array_free(installations);
}

static void sys_exit(int code) {
    sys_free();
    exit(code);
}

static void sys_err(const char *msg) {
    fprintf(stderr, "Error: %s\n", msg);
    sys_exit(1);
}

int main() {
    char input[10];

    while (1) {
        printf("Do you want to search for Java installations "
               "using quick or deep search? "
               "(q: quick search/f: full search/d: deep search) ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL)
            continue;

        input[strcspn(input, "\n")] = '\0';   // 移除换行

        if (strcmp(input, "q") == 0) {
            installations = jmr_search_quick();
            break;
        } else if (strcmp(input, "f") == 0) {
            installations = jmr_search_full();
            break;
        } else if (strcmp(input, "d") == 0) {
            installations = jmr_search_deep();
            break;
        } else {
            printf("Invalid input. Please enter 'q', 'f' or 'd'.\n");
        }
    }

    if (installations == NULL)
        sys_err("Cannot search any Java.");

    int count = get_len(installations);
    printf("\nFound %d Java installation(s):\n", count);
    printf("=================================================\n");

    for (int i = 0; i < count; i++)
        print_java_info(i + 1, installations[i]);

    sys_exit(0);
    return 0;
}