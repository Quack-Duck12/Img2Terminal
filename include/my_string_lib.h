#ifndef MY_STRING_LIB_H
#define MY_STRING_LIB_H

#include <string.h>

static inline int StrStartsWith(const char *str, const char *prefix){
    return strncmp(str, prefix, strlen(prefix)) == 0;
}

#endif /* MY_STRING_LIB_H */
