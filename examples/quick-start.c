#include <javamgr/info.h>
#include <javamgr/search.h>
#include <stdio.h>
#include <stdlib.h>

static jmr_java_info** installations = NULL;

static int get_len(jmr_java_info** arr) {
    int len = 0;
    while (arr && arr[len]) len++;
    return len;
}

static void sys_cleanup(void) {
    if (installations) {
        jmr_java_info_array_free(installations);
        installations = NULL;
    }
}

int main(void) {
    atexit(sys_cleanup);

    printf("Discovering Java installations...\n");
    installations = jmr_search_quick();
    if (!installations) {
        printf("Error: Cannot search any Java.\n");
        return 1;
    }

    int count = get_len(installations);
    printf("Found %d Java installation(s):\n", count);
    printf("=================================================\n");

    for (int i = 0; i < count; i++) {
        printf("%d.\tName: \t\t%s\n", i + 1, jmr_java_info_get_name(installations[i]));
        printf("\tVersion: \t%s\n", jmr_java_info_get_version(installations[i]));
        printf("\tPath: \t\t%s\n", jmr_java_info_get_path(installations[i]));
        printf("\tVendor: \t%s\n", jmr_java_info_get_vendor(installations[i]));
        printf("\tArchitecture: \t%s\n", jmr_java_info_get_architecture(installations[i]));
        printf("\tJava Home: \t%s\n", jmr_java_info_get_homepath(installations[i]));
        printf("---------------------------------------\n");
    }

    return 0;
}