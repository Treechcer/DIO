#ifndef PARSER__H
#define PARSER__H

#include "ast.h"
#include "../libraries/data/macros.h"

typedef enum{
    INTSUM = 0,
    CONCATSUM,
    SUB,
    MULT,
    DIVI,
    CONVERT,
    FCALL,
} actionTypes;

typedef enum {
    NOTLOWLEVER = 0,
    OUT,
    EXEC,
    WARNING,
    ERROR,
    LENGTH,
    INPUT,
    TYPE,
    EXIT,
} funcType;

typedef enum {
    STRINGARRAYTYPE = 0,
    NUMBERARRAYTYPE,
} arrayType;

typedef struct arrayVar{
    arrayType type; //maybe not needed? I can just put it as variableType?
    int length;
    union value {
        char* stringValue;
        double* numberValue;
    } value;
} arrayVar;


typedef struct {
    int index;
    int intialised; //TODO: check and use this
    char* type;
    char* name;
    union {
        int intVal;
        double floatVal;
        //char* stringVal;
        arrayVar arrayVar;
        dynamicNode structValues;
    } data;
    variableTypes typedVar;
} varStruct;

typedef struct {
    int index;
    int initialised;
    int nameSpace;
    int publicity;
    funcType funcType;
    char* name;
    Node* codeBlock;
    dynamicNode inputs;
    variableTypes returnType;
} funcStruct;

typedef struct {
    int index;
    int intialised;
    char* name;
} gotoStruct;

typedef struct {
    int namespace;
    char* name;
    dynamicNode enumValues;
} enumStruct;

typedef struct {
    int namespace;
    char* name;
    dynamicNode structAttribute;
} structStruct;

typedef struct {
    variableTypes varType;
    union {
        char* stringVal;
        int intVal;
        float floatVar;
        double* numberArrayValue;
        int* nullVal; //add like null or something to this when needed?
    } value;
    union {
        int lenght;
    } arbitraryData;
} binOpResult;

typedef struct {
    variableTypes variableType;
    union {
        char* strVal;
        double doubleVal;
    } result;
} enumResult;

typedef struct funcStack {
    char* name;
} funcStack;

typedef struct stackTrace {
    funcStack trace[48]; //is this enough?, maybe dynamicFuncStack would be preffered?
    int currentFuncIndex; //index of newest function trace
} stackTrace;

typedef struct programState{
    int isInFunc;
    int nodePos;
    int isContinue; //for loops
    int isBreak; //for loops
    int isInLoop;
    binOpResult* funcReturn; //parse is void, I don't know if I can change it's type to something?
    stackTrace stack;
} programState;

void entryPointParser(Node* ast);
void parse(Node* ast);
void createLowLevelFunc(char* name, dynamicNode inputs, variableTypes returnType, funcType funcType, char* namespace);
void initLowLevelFuncs(void);
void activeteLowLevelFuncs(char* namespace);

STRUCT_DYNAMIC_ARR_MACRO(varStruct, dynamicVar)
STRUCT_DYNAMIC_ARR_MACRO(funcStruct, dynamicFunc)
STRUCT_DYNAMIC_ARR_MACRO(gotoStruct, dynamicGoto)
STRUCT_DYNAMIC_ARR_MACRO(enumStruct, dynamicEnums)
STRUCT_DYNAMIC_ARR_MACRO(structStruct, dynamicStructs)

#endif