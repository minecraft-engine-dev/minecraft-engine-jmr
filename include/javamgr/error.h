#ifndef JAVAMGR_ERROR_H
#define JAVAMGR_ERROR_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    JMR_OK              = 0,
    JMR_ERR_NOT_FOUND   = 1,
    JMR_ERR_INVALID_PATH = 2,
    JMR_ERR_EXECUTE     = 3,
    JMR_ERR_IO          = 4,
    JMR_ERR_RUNTIME     = 5,
    JMR_ERR_TIMEOUT     = 6,
    JMR_ERR_OTHER       = 7,
} jmr_error;

JMR_EXPORT void jmr_free_string(char* str);

#ifdef __cplusplus
}
#endif

#endif
