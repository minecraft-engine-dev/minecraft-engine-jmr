#ifndef JAVAMGR_EXECUTE_H
#define JAVAMGR_EXECUTE_H

#include <stddef.h>
#include "common.h"
#include "error.h"
#include "info.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jmr_java_redirect jmr_java_redirect;
typedef struct jmr_java_runner jmr_java_runner;

JMR_EXPORT jmr_java_redirect* jmr_java_redirect_new(void);
JMR_EXPORT void jmr_java_redirect_free(jmr_java_redirect* redirect);
JMR_EXPORT jmr_java_redirect* jmr_java_redirect_set_output(jmr_java_redirect* redirect, const char* path);
JMR_EXPORT jmr_java_redirect* jmr_java_redirect_set_output_append(jmr_java_redirect* redirect, const char* path);
JMR_EXPORT jmr_java_redirect* jmr_java_redirect_set_error(jmr_java_redirect* redirect, const char* path);
JMR_EXPORT jmr_java_redirect* jmr_java_redirect_set_error_append(jmr_java_redirect* redirect, const char* path);
JMR_EXPORT jmr_java_redirect* jmr_java_redirect_set_input(jmr_java_redirect* redirect, const char* path);

JMR_EXPORT jmr_java_runner* jmr_java_runner_new(void);
JMR_EXPORT void jmr_java_runner_free(jmr_java_runner* runner);

JMR_EXPORT jmr_java_runner* jmr_java_runner_set_java(jmr_java_runner* runner, const jmr_java_info* java);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_jar(jmr_java_runner* runner, const char* jar);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_main_class(jmr_java_runner* runner, const char* cls);
JMR_EXPORT jmr_java_runner* jmr_java_runner_add_classpath(jmr_java_runner* runner, const char* path);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_module_path(jmr_java_runner* runner, const char* path);
JMR_EXPORT jmr_java_runner* jmr_java_runner_add_opens(jmr_java_runner* runner, const char* module, const char* pkg, const char* target);
JMR_EXPORT jmr_java_runner* jmr_java_runner_add_exports(jmr_java_runner* runner, const char* module, const char* pkg, const char* target);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_system_property(jmr_java_runner* runner, const char* key, const char* val);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_min_memory(jmr_java_runner* runner, size_t bytes);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_max_memory(jmr_java_runner* runner, size_t bytes);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_env(jmr_java_runner* runner, const char* key, const char* val);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_workdir(jmr_java_runner* runner, const char* path);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_timeout(jmr_java_runner* runner, unsigned long timeout_ms);
JMR_EXPORT jmr_java_runner* jmr_java_runner_set_redirect(jmr_java_runner* runner, jmr_java_redirect* redirect);
JMR_EXPORT jmr_java_runner* jmr_java_runner_add_arg(jmr_java_runner* runner, const char* arg);

JMR_EXPORT const char* jmr_java_runner_execute(jmr_java_runner* runner);

#ifdef __cplusplus
}
#endif

#endif
