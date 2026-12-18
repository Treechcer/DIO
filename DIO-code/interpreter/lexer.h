#ifndef LEXER_H
#define LEXER_H

#include "../libraries/dynamic_array.h"

dynamicToken lex(const char* code, char* fileName, dynamicToken toks, int isLast, char* namespace, int captureUnknown);
//void freeToks(dynamicToken toks);

#endif