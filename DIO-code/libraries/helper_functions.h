#ifndef HELPER_FUNCTIONS__H
#define HELPER_FUNCTIONS__H

#include <stdbool.h>
#include <string.h>

#include "../interpreter/token.h"

typedef struct fileReadReturn{
    int size;
    char* content;
    int exists;
} fileReadReturn;

long int convertToLongInt(char* value);
int convertToInt(char* value);
float convertToFloat(char* value);
double convertToDouble(char* value);
bool isDigit(char ch);
bool isAlpha(char c);
Token createToken(char* value, TokenType identifier, Position pos);
Position createPosition(int start, int end, int line, char* file, char* namespace);
size_t getStringSize(const char* string);
bool isAlphaString(char* c);
fileReadReturn readFile(char* fName);
int getIndexFromInput(char* name);
Position* copyPos(Position* input);
int checkIfValidFileEnd(char* fileName);
int getNamespaceMap(char* namespace);
char* namespaceNameFromIndex(int index);

#endif