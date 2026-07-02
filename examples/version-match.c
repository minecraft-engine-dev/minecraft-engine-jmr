#include <javamgr/info.h>
#include <javamgr/search.h>
#include <javamgr/version.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("=== Version Match Example ===\n\n");

    jmr_java_info** all = jmr_search_quick();
    if (!all) {
        printf("No Java installations found.\n");
        return 1;
    }

    int total = jmr_java_info_get_array_len(all);
    printf("Found %d Java installation(s):\n\n", total);

    for (int i = 0; i < total; i++) {
        const jmr_java_version* v = jmr_java_info_get_parsed_version(all[i]);
        printf("  [%d] %s %s", i + 1,
               jmr_java_info_get_name(all[i]),
               jmr_java_info_get_version(all[i]));
        if (v) printf("  (parsed: %d.%d.%d)", v->major, v->minor, v->patch);
        printf("\n");
    }

    printf("\n--- Filter: Java 17 ---\n");
    jmr_java_info** j17 = jmr_filter_by_version(all, "17");
    int n17 = j17 ? jmr_java_info_get_array_len(j17) : 0;
    printf("Found %d Java 17 installation(s)\n", n17);

    printf("\n--- Best Match: Java 17 ---\n");
    jmr_java_info* best = jmr_best_match(all, "17");
    if (best) {
        printf("Best: %s %s\n",
               jmr_java_info_get_name(best),
               jmr_java_info_get_version(best));
    } else {
        printf("No match found\n");
    }

    printf("\n--- Check: Is JDK? ---\n");
    for (int i = 0; i < total && i < 3; i++) {
        printf("  [%d] %s: is_jdk=%d\n", i + 1,
               jmr_java_info_get_version(all[i]),
               jmr_java_info_is_jdk(all[i]));
    }

    free(j17);
    jmr_java_info_array_free(all);
    return 0;
}
