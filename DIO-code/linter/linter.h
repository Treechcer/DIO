#ifndef __LINTER__H__
#define __LINTER__H__

#include "../libraries/dynamic_array.h"

typedef enum { //array index
    STDNAMESPACE = 0,
    INCORRECTNAMESPACE,
} warningNames;

typedef struct {
    char* text;
    int isSet;
    Position pos;
    warningNames warnType;
} lintError;

STRUCT_DYNAMIC_ARR_MACRO(lintError, dynamicLintError)

typedef struct {
    char* file; // "ID"
    dynamicLintError errors;
} fileWarnings;

STRUCT_DYNAMIC_ARR_MACRO(fileWarnings, dynamicFile)

void runLinter(char* fileName);

#endif  //!__LINTER__H__