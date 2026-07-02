#include <stdio.h>
#include <javamgr/info.h>
#include <javamgr/home.h>

int main() {
    jmr_java_info* info = jmr_get_javahome();
    printf("Name: %s", jmr_java_info_get_name(info));
    printf("Version: %s", jmr_java_info_get_version(info));
    printf("Path: %s", jmr_java_info_get_path(info));
    printf("Vendor: %s", jmr_java_info_get_vendor(info));
    printf("Architecture: %s", jmr_java_info_get_architecture(info));
    printf("Java Home: %s", jmr_java_info_get_homepath(info));
}