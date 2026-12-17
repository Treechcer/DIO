#ifndef __LINTER__H__
#define __LINTER__H__

#include "../libraries/dynamic_array.h"

typedef enum {
    NOFIND = -1, //used in when finding linter errors
    NOWARN = 0,
} LintWarnType;

typedef struct {
    Position pos;
    LintWarnType type;
    char* text;
} warning;

STRUCT_DYNAMIC_ARR_MACRO(warning, dynamicWarning)

typedef struct {
    char* file;
    dynamicWarning dynamicWarning;
} fileWarnings;

STRUCT_DYNAMIC_ARR_MACRO(warning, dynamicFileWarning)

void runLinter(char* fileName);

#endif  //!__LINTER__H__