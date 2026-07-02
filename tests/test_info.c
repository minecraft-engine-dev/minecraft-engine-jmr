#include <javamgr/info.h>
#include <javamgr/search.h>
#include <javamgr/version.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;
static int tests = 0;

#define TEST(name, expr) do { \
    tests++; \
    if (!(expr)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", name, __LINE__); \
        failures++; \
    } else { \
        printf("PASS: %s\n", name); \
    } \
} while(0)

int main(void) {
    printf("=== Java Manager Test Suite ===\n\n");

    printf("--- Version Parsing ---\n");
    jmr_java_version v17 = jmr_java_version_parse("17.0.19");
    TEST("parse major", v17.major == 17);
    TEST("parse minor", v17.minor == 0);
    TEST("parse patch", v17.patch == 19);
    TEST("parse security", v17.security == 0);

    jmr_java_version v8 = jmr_java_version_parse("1.8.0_482");
    TEST("parse legacy major", v8.major == 1);
    TEST("parse legacy minor", v8.minor == 8);
    TEST("parse legacy patch", v8.patch == 0);
    TEST("parse legacy security", v8.security == 482);

    printf("\n--- Version Matching ---\n");
    TEST("match exact 17.0.19", jmr_java_version_matches(&v17, "17.0.19"));
    TEST("match major 17", jmr_java_version_matches(&v17, "17"));
    TEST("match 17.0", jmr_java_version_matches(&v17, "17.0"));
    TEST("not match 21", !jmr_java_version_matches(&v17, "21"));
    TEST("not match 17.1", !jmr_java_version_matches(&v17, "17.1"));

    printf("\n--- Version Comparison ---\n");
    jmr_java_version v21 = jmr_java_version_parse("21.0.11");
    TEST("cmp 17 < 21", jmr_java_version_cmp(&v17, &v21) < 0);
    TEST("cmp 21 > 17", jmr_java_version_cmp(&v21, &v17) > 0);
    TEST("cmp equal", jmr_java_version_cmp(&v17, &v17) == 0);

    printf("\n--- JAVA_HOME ---\n");
    jmr_java_info* home = jmr_get_javahome();
    if (home) {
        TEST("home name not null", jmr_java_info_get_name(home) != NULL);
        TEST("home version not null", jmr_java_info_get_version(home) != NULL);
        TEST("home path not null", jmr_java_info_get_path(home) != NULL);
        printf("  JAVA_HOME: %s %s\n",
               jmr_java_info_get_name(home),
               jmr_java_info_get_version(home));
        jmr_java_info_free(home);
    } else {
        printf("  SKIP: JAVA_HOME not set\n");
    }

    printf("\n--- Quick Search ---\n");
    jmr_java_info** list = jmr_search_quick();
    if (list) {
        int count = jmr_java_info_get_array_len(list);
        TEST("quick search finds Java", count > 0);
        printf("  Found %d Java installation(s):\n", count);
        for (int i = 0; i < count; i++) {
            printf("    [%d] %s %s\n", i+1,
                   jmr_java_info_get_name(list[i]),
                   jmr_java_info_get_version(list[i]));
        }

        printf("\n--- Filter by Version ---\n");
        jmr_java_info** filtered = jmr_filter_by_version(list, "17");
        if (filtered) {
            int fcount = jmr_java_info_get_array_len(filtered);
            TEST("filter found Java 17", fcount > 0);
            printf("  Java 17 installations: %d\n", fcount);
            jmr_java_info* best = jmr_best_match(list, "17");
            TEST("best match not null", best != NULL);
            if (best) {
                const jmr_java_version* bv = jmr_java_info_get_parsed_version(best);
                TEST("best match version parsed", bv != NULL);
                printf("  Best Java 17: %s (major=%d)\n",
                       jmr_java_info_get_version(best),
                       bv ? bv->major : -1);
            }
            free(filtered);
        }

        jmr_java_info_array_free(list);
    } else {
        printf("  SKIP: No Java found in PATH\n");
    }

    printf("\n=== Results: %d/%d passed ===\n",
           tests - failures, tests);
    return failures > 0 ? 1 : 0;
}
