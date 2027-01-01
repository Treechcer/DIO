#include <string.h>
#include <math.h>
#include <time.h>
#include <stdlib.h>

#include "../libraries/dynamic_array.h"
#include "ast.h"
#include "parser.h"
#include "../libraries/helper_functions.h"
#include "../libraries/data/globals.h"
#include "../libraries/errors.h"
#include "../app/app_info.h"

//predef

int getVarIndexByName(char* name);
int getVariableIntValue(int index);
double getVariableFloatValue(int index);
char* getVariableStringValue(int index);
void parseGeneric(Node* node);
double* getVariableNumArrayValue(int index);
void parseFunctionCall_(Node* node);
void parseExitNode();

dynamicVar g_vars = {0,0,0};
dynamicGoto g_gotos = {0,0,0};
dynamicFunc g_funcs = {0,0,0};
dynamicEnums g_enums = {0,0,0};
dynamicStructs g_structs = {0,0,0};
programState program = {0,0,0,0,0,0,0};

int g_skipelse = 0;

int checkCompatibleVarType(variableTypes var1, variableTypes var2, actionTypes action){
    if ((action == INTSUM || action == SUB || action == MULT || action == DIVI) &&  (var1 == INTVAR || var1 == FLOATVAR) && (var2 == INTVAR || var2 == FLOATVAR)){
        return 1;
    }
    else if ((action == CONVERT) && (var1 == INTVAR || var1 == FLOATVAR || var1 == STRINGVAR) && (var2 == INTVAR || var2 == FLOATVAR || var2 == STRINGVAR)){
        //this is more of an generally converting to another type, that shall be handled elsewhere
        return 1;
    }
    else if ((action == FCALL) && ((var1 == UNKNOWNVARTYPE || var2 == UNKNOWNVARTYPE) ||  (var1 == var2) || ((var1 == INTVAR || var1 == FLOATVAR || var1 == NUMBERARRAY) && (var2 == INTVAR || var2 == FLOATVAR || var2 == NUMBERARRAY)))){
        return 1;
    }
    else if ((action == CONCATSUM) && (var1 == STRINGVAR) && (var2 == STRINGVAR)){
        return 1;
    }

    return 0;
}

int getStructGIndex(char* name, int namespace, Position* pos){
    for (int i = 0; i < g_structs.count; i++){
        if (g_structs.items[i].namespace == namespace && strcmp(g_structs.items[i].name, name) == 0){
            return i;
        }
    }

    raiseRuntimeErrorMacro(*pos, "Could not find specified enum or it's value in the namespace"); 
}

enumResult getEnumValue(int namespace, char* name, char* valueCall, Position* pos){
    enumResult ret;
    for (int i = 0; i < g_enums.count; i++){
        if (g_enums.items[i].namespace == namespace && strcmp(g_enums.items[i].name, name) == 0){
            for (int j = 0; j < g_enums.items[i].enumValues.count; j++){
                int indexVar = getVarIndexByName(valueCall);
                double valueToFind = 0;
                if (indexVar != -1){
                    if (g_vars.items[indexVar].typedVar == INTVAR){
                        valueToFind = g_vars.items[indexVar].data.intVal;
                    }
                    else if (g_vars.items[indexVar].typedVar == FLOATVAR){
                        valueToFind = g_vars.items[indexVar].data.floatVal;
                    }
                    else{
                        raiseRuntimeErrorMacro(*pos, "Type is not supported into enum as a variable");
                    }
                }


                if (strcmp(valueCall, g_enums.items[i].enumValues.items[j]->data.enumValuesNode->name) == 0){
                    ret.variableType = FLOATVAR;
                    ret.result.doubleVal = g_enums.items[i].enumValues.items[j]->data.enumValuesNode->value;
                    return ret;
                }
                else if (convertToDouble(valueCall) == g_enums.items[i].enumValues.items[j]->data.enumValuesNode->value || (valueToFind == g_enums.items[i].enumValues.items[j]->data.enumValuesNode->value && indexVar != -1)){
                    ret.variableType = STRINGVAR;
                    ret.result.strVal = g_enums.items[i].enumValues.items[j]->data.enumValuesNode->name;
                    return ret;
                }
            }
        }
    }

    raiseRuntimeErrorMacro(*pos, "Could not find specified enum or it's value in the namespace");
}

void createLowLevelFunc(char* name, dynamicNode inputs, variableTypes returnType, funcType funcType, char* namespace){
    funcStruct tempFunc = {.index = g_funcs.count, .name = name, .initialised = 0, .codeBlock = NULL, .funcType = funcType, .returnType = returnType, .nameSpace = getNamespaceMap(namespace), .publicity = 1};
    tempFunc.inputs = inputs;
    DYN_PUSH(tempFunc, g_funcs);
}

void activeteLowLevelFuncs(char* namespace){
    int ns = getNamespaceMap(namespace);

    for (int i = 0; i < g_funcs.count; i++){
        if (g_funcs.items[i].nameSpace == ns){
            g_funcs.items[i].initialised = 1;
        } 
    }
}

void callLowLevelFunc(int index, Node* node){
    program.funcReturn = NULL;
    funcType type = g_funcs.items[index].funcType;

    if (g_funcs.items[index].initialised == 0){
        raiseRuntimeErrorMacro(*node->pos, "This function was not activated, maybe try #include <STD>?");
    }

    if (type == OUT){
        int varIndex = getVarIndexByName("a");

        //int varIndex = g_vars.count - 1; //this can't work sadly, also I want to add scopes later!
        if (g_vars.items[varIndex].typedVar == STRINGVAR){
            printf("%s\n", getVariableStringValue(varIndex));
        }
        else if (g_vars.items[varIndex].typedVar == FLOATVAR){
            printf("%.1f\n", getVariableFloatValue(varIndex));
        }
        else if (g_vars.items[varIndex].typedVar == INTVAR){
            printf("%i\n", getVariableIntValue(varIndex));
        }
        else if (g_vars.items[varIndex].typedVar == NUMBERARRAY){
            printf("{");
            double* nums = getVariableNumArrayValue(varIndex);
            
            for (int i = 0; i < g_vars.items[varIndex].data.arrayVar.length; i++){
                printf("%.1f", nums[i]);
                if (i != g_vars.items[varIndex].data.arrayVar.length - 1){
                    printf(", ");
                }
            }

            printf("}\n");
        }
        else{
            printf("\n%i\n", g_vars.items[varIndex].typedVar);
            raiseRuntimeErrorMacro(*node->pos, "Incorrect type in 'out' function call.");
        }
    }
    else if (type == TYPE){
        int varIndex = getVarIndexByName("a");
        program.funcReturn = malloc(sizeof(binOpResult));
        program.funcReturn->varType = STRINGVAR;

        char* NORMALISEDNAME = "";
        int len;

        if (g_vars.items[varIndex].typedVar == STRINGVAR){
            NORMALISEDNAME = "STRING";
        }
        else if (g_vars.items[varIndex].typedVar == INTVAR){
            NORMALISEDNAME = "INT";
        }
        else if (g_vars.items[varIndex].typedVar == FLOATVAR){
            NORMALISEDNAME = "FLOAT";
        }
        else if (g_vars.items[varIndex].typedVar == NUMBERARRAY){
            NORMALISEDNAME = "INT[]";
        }
        else {
            NORMALISEDNAME = "UNKNOWN";
        }

        program.funcReturn->value.stringVal = NORMALISEDNAME;
        program.funcReturn->arbitraryData.lenght = strlen(NORMALISEDNAME);
    }
    else if (type == EXEC){
        system(getVariableStringValue(getVarIndexByName("a")));
    }
    else if (type == WARNING){
        int varIndex = getVarIndexByName("a");
        char* msgVal = g_vars.items[varIndex].data.arrayVar.value.stringValue;
        raiseWarningMacro(*node->pos, msgVal);
    }
    else if (type == ERROR){
        int varIndex = getVarIndexByName("a");
        raiseRuntimeErrorMacro(*node->pos, g_vars.items[varIndex].data.arrayVar.value.stringValue);
    }
    else if (type == LENGTH){
        int varIndex = getVarIndexByName("a");
        if (g_vars.items[varIndex].typedVar == NUMBERARRAY || g_vars.items[varIndex].typedVar == STRINGVAR){
            program.funcReturn = malloc(sizeof(binOpResult));
            program.funcReturn->value.intVal = g_vars.items[varIndex].data.arrayVar.length;
            program.funcReturn->varType = INTVAR;
        }
        else {
            raiseRuntimeErrorMacro(*node->pos, "Incompatible type for 'length' as an argument");
        }
    }
    else if (type == INPUT){
        int varIndex = getVarIndexByName("a");
        char buffer[4096];
        //printf("%s", g_vars.items[varIndex].data.arrayVar.value.stringValue);

        if (fgets(buffer, sizeof(buffer), stdin)){
            program.funcReturn = malloc(sizeof(binOpResult));
            buffer[strcspn(buffer, "\n")] = '\0'; // removes the enter '\n'
            program.funcReturn->value.stringVal = strdup(buffer);
            program.funcReturn->varType = STRINGVAR;   
        }
        else{
            program.funcReturn->value.stringVal = "";
            program.funcReturn->varType = STRINGVAR;
        }
    }
    else if (type == NOTLOWLEVER){
       raiseRuntimeErrorMacro(*node->pos, "Low level func was called, but wasn't low level func?"); 
    }
    else if (type == EXIT){
        parseExitNode();
    }
    else{
        raiseRuntimeErrorMacro(*node->pos, "Type not implemented");
    }

    if (program.funcReturn == NULL && g_funcs.items[index].returnType != UNKNOWNVARTYPE){
        //printf("Function '%s' should've returned something but didn't\n", g_funcs.items[index].name);
        //exit(1);
        raiseRuntimeErrorMacro(*node->pos, "Function should've returned something but didn't");
    }
    else if (program.funcReturn != NULL && g_funcs.items[index].returnType == UNKNOWNVARTYPE){
        //printf("Function '%s' returned something but shouldn't have\n", g_funcs.items[index].name);
        //exit(1);
        raiseRuntimeErrorMacro(*node->pos, "Function returned something but shouldn't have");
    }
}

int getFuncIndexByName(char* name, int namespace){
    for(int i = 0; i < g_funcs.count; i++){
        if (strcmp(name, g_funcs.items[i].name) == 0 && namespace == g_funcs.items[i].nameSpace){
            return g_funcs.items[i].index;
        }
    }

    return -1;
}

void callFunctionByName(char* name, int namespace, Position* pos){
    program.isInFunc = 1;

    for(int i = 0; i < g_funcs.count; i++){
        if (strcmp(name, g_funcs.items[i].name) == 0 && namespace == g_funcs.items[i].nameSpace){

            if (g_funcs.items[i].publicity == 0 && g_funcs.items[i].nameSpace != pos->nameSpace){
                char buffer[256];
                snprintf(buffer, sizeof(buffer) / sizeof(char), "Function '%s' is not public and is not called from it's namespace\n", name);
                raiseRuntimeErrorMacro(*pos, buffer)
            }

            program.funcReturn = NULL;
            parse(g_funcs.items[i].codeBlock);

            if (program.funcReturn == NULL && g_funcs.items[i].returnType != UNKNOWNVARTYPE){
                char buffer[256];
                snprintf(buffer, sizeof(buffer) / sizeof(char), "Function '%s' should've returned something but didn't\n", name);
                raiseRuntimeErrorMacro(*pos, buffer)
            }
            else if (program.funcReturn != NULL && g_funcs.items[i].returnType == UNKNOWNVARTYPE){
                char buffer[256];
                snprintf(buffer, sizeof(buffer) / sizeof(char), "Function '%s' returned something but shouldn't have\n", name);
                raiseRuntimeErrorMacro(*pos, buffer)
            }
            else if (program.funcReturn == NULL && g_funcs.items[i].returnType == UNKNOWNVARTYPE){
                program.funcReturn = malloc(sizeof(binOpNode));
                program.funcReturn->varType = NULLVAR;
                program.funcReturn->value.nullVal = NULL; //is this best value?
            }

            break;
        }
    }
    program.isInFunc = 0;
}

int isFunctionLowLevel(int index){
    return g_funcs.items[index].funcType;
}

int getVarIndexByName(char* name){
    //TODO: test if this is correct?
    if (name == NULL || g_vars.items == NULL || g_vars.count <= 0) {
        return -1;
    };

    for(int i = g_vars.count - 1; i >= 0; i--){
        if (strcmp(name, g_vars.items[i].name) == 0){
            //printf("%i\n", i);
            return g_vars.items[i].index;
        }
    }
    //printf("-1\n");
    return -1;
}

double getVarValueIntByName(char* name){
    for(int i = 0; i < g_vars.count; i++){
        if (strcmp(name, g_vars.items[i].name) == 0){
            return g_vars.items[i].data.intVal;
        }
    }

    return NAN;
}

double getVarValueByName(char* name){
    for(int i = 0; i < g_vars.count; i++){
        if (strcmp(name, g_vars.items[i].name) == 0){
            if (strcmp(g_vars.items[i].type, "float") == 0){
                return g_vars.items[i].data.floatVal;
            }
            return g_vars.items[i].data.intVal;
        }
    }

    return NAN;
}

double getVariableFloatValue(int index) {
    return g_vars.items[index].data.floatVal;
}

int getVariableIntValue(int index) {
    return g_vars.items[index].data.intVal;
}

char* getVariableStringValue(int index) {
    return g_vars.items[index].data.arrayVar.value.stringValue;
}

double* getVariableNumArrayValue(int index) {
    return g_vars.items[index].data.arrayVar.value.numberValue;
}

int getVariableNumArrayLength(int index) {
    return g_vars.items[index].data.arrayVar.length;
}

int generateRandomMaybeNode(){
    return (int) rand() & 1;
}

binOpResult* evalBinOp(Node* node){
    binOpResult* res = malloc(sizeof(binOpResult));
    if (node == NULL) {
        res->varType = FLOATVAR;
        res->value.floatVar = NAN;
        return res;
    }
    if (node->type == STRINGNODE){
        if (node->arbitraryData.isNegation == 1){
            raiseRuntimeErrorMacro(*node->pos, "Strings cannot be negated.");
        }
        res->varType = STRINGVAR;
        res->value.stringVal = node->data.stringNode->value;
        res->arbitraryData.lenght = node->data.stringNode->length;
        return res;
    }
    if (node->type == NUMBERNODE) {
        res->varType = FLOATVAR;
        res->value.floatVar = node->data.numberNode->value;
        if (node->arbitraryData.isNegation == 1){
            res->value.floatVar = !node->data.numberNode->value;
        }
        return res;
    }
    if (node->type == ENUMACESS){
        enumResult enumRes = getEnumValue(node->data.enumAccessNode->namespace, node->data.enumAccessNode->enumName, node->data.enumAccessNode->accessorName, node->pos);
        if (enumRes.variableType == FLOATVAR){
            res->varType = FLOATVAR;
            res->value.floatVar = enumRes.result.doubleVal;
        }
        else if (enumRes.variableType == STRINGVAR){
            res->varType = STRINGVAR;
            res->value.stringVal = enumRes.result.strVal;
        }

        return res;
    }
    if (node->type == STRUCTACCESS){
        res->varType = node->data.structAccessNode->varType;
        if (res->varType == FLOATVAR || res->varType == INTVAR){
            int index = getVarIndexByName(node->data.structAccessNode->variableName);
            if (index == -1){
                raiseRuntimeErrorMacro(*node->pos, "Variable not found");
            }

            res->varType = FLOATVAR;
            varStruct* ref = &g_vars.items[index];
            for (int i = 0; i < ref->data.structValues.count; i++){
                if (strcmp(ref->data.structValues.items[i]->data.variableNode->name, node->data.structAccessNode->structMemberName) == 0){
                    res->value.floatVar = ref->data.structValues.items[i]->data.variableNode->value->data.numberNode->value;
                    return res;
                }
            }
        }
        else if (res->varType == STRINGVAR){ // TODO TEST
            int index = getVarIndexByName(node->data.structAccessNode->variableName);
            if (index == -1){
                raiseRuntimeErrorMacro(*node->pos, "Variable not found");
            }

            varStruct* ref = &g_vars.items[index];
            for (int i = 0; i < ref->data.structValues.count; i++){
                if (strcmp(ref->data.structValues.items[i]->data.variableNode->name, node->data.structAccessNode->structMemberName) == 0){
                    res->value.stringVal = ref->data.structValues.items[i]->data.variableNode->value->data.stringNode->value;
                    return res;
                }
            } 
        }
        else{
            raiseRuntimeErrorMacro(*node->pos, "Struct acess type was not added into binop parser");
        }
    }

    if (node->type == VARIABLENODE) {
        int varIndex = getVarIndexByName(node->data.variableNode->name);
        if (varIndex != -1) {
            if (g_vars.items[varIndex].typedVar == STRINGVAR) {
                if (node->arbitraryData.isNegation == 1){
                    raiseRuntimeErrorMacro(*node->pos, "Strings cannot be negated.");
                }

                res->varType = STRINGVAR;
                res->value.stringVal = getVariableStringValue(varIndex);
                return res;
            } else if (g_vars.items[varIndex].typedVar == INTVAR) {
                res->varType = INTVAR;
                res->value.intVal = getVariableIntValue(varIndex);

                if (node->arbitraryData.isNegation == 1){
                    res->value.intVal = !res->value.intVal;
                }

                return res;
            } else if (g_vars.items[varIndex].typedVar == FLOATVAR) {
                res->varType = FLOATVAR;
                res->value.floatVar = getVariableFloatValue(varIndex);

                if (node->arbitraryData.isNegation == 1){
                    res->value.floatVar = !res->value.floatVar;
                }

                return res;
            }
            else if (g_vars.items[varIndex].typedVar == NUMBERARRAY){
                if (node->arbitraryData.isNegation == 1){
                    raiseRuntimeErrorMacro(*node->pos, "Number arrays cannot be negated.");
                }

                if (node->data.variableNode->lastIndex == NULL){
                    res->varType = NUMBERARRAY;
                    //res->value.floatVar = getVariableNumArrayValue(varIndex)[g_vars.items[varIndex].data.arrayVar.value.];
                    res->value.numberArrayValue = g_vars.items[varIndex].data.arrayVar.value.numberValue;
                    res->arbitraryData.lenght = g_vars.items[varIndex].data.arrayVar.length;
                    return res;
                }
                else{
                    res->varType = FLOATVAR;
                    int indexArr = getIndexFromInput(node->data.variableNode->lastIndex);
                    if (indexArr == -1){
                        raiseRuntimeErrorMacro(*node->pos, "Incorrect input in array access.");
                    }
                    res->value.floatVar = g_vars.items[varIndex].data.arrayVar.value.numberValue[indexArr];
                    return res;
                }
            }
        }
        
        raiseRuntimeErrorMacro(*node->pos, "Incorrect var type for binary operations.");
    }
    if (node->type == MAYBENODE){
        res->varType = FLOATVAR;
        res->value.floatVar = generateRandomMaybeNode();
        return res;
    }

    if (node->type == RETRUNNODE){
        return evalBinOp(node->data.nodeRetun->binOpNode);
    }

    if (node->type == BINOPNODE){
        binOpResult* left = evalBinOp(node->data.binOpNode->left);
        binOpResult* right = evalBinOp(node->data.binOpNode->right);

        switch (node->data.binOpNode->op) {
            case PLUS:{
                if (checkCompatibleVarType(left->varType, right->varType, INTSUM)){
                    double vLeft = 0.0, vRight = 0.0;
                    if (left->varType == INTVAR)
                        vLeft = left->value.intVal;
                    else if (left->varType == FLOATVAR)
                        vLeft = left->value.floatVar;
                    if (right->varType == INTVAR)
                        vRight = right->value.intVal;
                    else if (right->varType == FLOATVAR)
                        vRight = right->value.floatVar;

                    res->varType = FLOATVAR;
                    res->value.floatVar = vLeft + vRight;

                    free(left);
                    free(right);
                    
                    return res;
                }
                else if (checkCompatibleVarType(left->varType, right->varType, CONCATSUM)){
                    char* vLeft = left->value.stringVal;
                    char* vRight = right->value.stringVal;

                    char buffer[strlen(vLeft) + strlen(vRight)];

                    strcpy(buffer, vLeft);
                    strcat(buffer, vRight);
                    
                    res->varType = STRINGVAR;
                    res->value.stringVal = buffer;

                    //printf("%s", buffer);

                    free(left);
                    free(right);

                    return res;
                }

                raiseRuntimeErrorMacro(*node->pos, "Incorrect operation PLUS and types.");

                break;
            }
            case MINUS:{
                if (checkCompatibleVarType(left->varType, right->varType, MINUS)){
                    double vLeft = 0.0, vRight = 0.0;;
                    if (left->varType == INTVAR)
                        vLeft = left->value.intVal;
                    else if (left->varType == FLOATVAR)
                        vLeft = left->value.floatVar;
                    if (right->varType == INTVAR)
                        vRight = right->value.intVal;
                    else if (right->varType == FLOATVAR)
                        vRight = right->value.floatVar;

                    res->varType = FLOATVAR;
                    res->value.floatVar = vLeft - vRight;

                    free(left);
                    free(right);

                    return res;
                }

                raiseRuntimeErrorMacro(*node->pos, "Incorrect operation MINUS and types.");

                break;
            }
            case MUL:{
                if (checkCompatibleVarType(left->varType, right->varType, MUL)){
                    double vLeft = 0.0, vRight = 0.0;;
                    if (left->varType == INTVAR)
                        vLeft = left->value.intVal;
                    else if (left->varType == FLOATVAR)
                        vLeft = left->value.floatVar;
                    if (right->varType == INTVAR)
                        vRight = right->value.intVal;
                    else if (right->varType == FLOATVAR)
                        vRight = right->value.floatVar;
                    
                    res->varType = FLOATVAR;
                    res->value.floatVar = vLeft * vRight;

                    free(left);
                    free(right);

                    return res;
                }

                raiseRuntimeErrorMacro(*node->pos, "Incorrect operation MULTIPLY and types.");

                break;
            }
            case DIV:{
                if (checkCompatibleVarType(left->varType, right->varType, DIV)){
                    double vLeft = 0.0, vRight = 0.0;;
                    if (left->varType == INTVAR)
                        vLeft = left->value.intVal;
                    else if (left->varType == FLOATVAR)
                        vLeft = left->value.floatVar;
                    if (right->varType == INTVAR)
                        vRight = right->value.intVal;
                    else if (right->varType == FLOATVAR)
                        vRight = right->value.floatVar;

                    if (vRight == 0) raiseRuntimeErrorMacro(*node->pos, "You can't devide with zero.");

                    res->varType = FLOATVAR;
                    res->value.floatVar = vLeft / vRight;
                    
                    free(left);
                    free(right);

                    return res;
                }

                raiseRuntimeErrorMacro(*node->pos, "Incorrect operation DIVIDE and types.");

                break;
            }
            case POW:{
                if (checkCompatibleVarType(left->varType, right->varType, MUL)){
                    double vLeft = 0.0, vRight = 0.0;;
                    if (left->varType == INTVAR)
                        vLeft = left->value.intVal;
                    else if (left->varType == FLOATVAR)
                        vLeft = left->value.floatVar;
                    if (right->varType == INTVAR)
                        vRight = right->value.intVal;
                    else if (right->varType == FLOATVAR)
                        vRight = right->value.floatVar;

                    res->varType = FLOATVAR;
                    if (vRight == 0) {
                        res->value.floatVar = 1;
                        return res;
                    }
                    double num = vLeft;
                    for (size_t i = 0; i < vRight-1; i++){
                        num *= vLeft;
                    }

                    res->value.floatVar = num;
                    
                    free(left);
                    free(right);

                    return res;
                }

                raiseRuntimeErrorMacro(*node->pos, "Incorrect operation MUL and types.");
            }
            case LESSTHAN:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft < vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            case LESSOREQAUL:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft <= vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            case MORETHAN:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft > vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            case MOREOREQUAL:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft >= vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            case LEFTRIGHTEQUAL:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft == vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            case OROPERATOR:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft || vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            case ANDOPERATOR:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft == vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            case NOTEQUAL:{
                double vLeft = 0.0, vRight = 0.0;;
                if (left->varType == INTVAR)
                    vLeft = left->value.intVal;
                else if (left->varType == FLOATVAR)
                    vLeft = left->value.floatVar;
                if (right->varType == INTVAR)
                    vRight = right->value.intVal;
                else if (right->varType == FLOATVAR)
                    vRight = right->value.floatVar;

                res->varType = FLOATVAR;
                res->value.floatVar = (vLeft != vRight);
                
                free(left);
                free(right);
                
                return res;
            }
            default:
                raiseRuntimeErrorMacro(*node->pos, "Binop was not correct");
                break;
        }
    }

    res->varType = UNKNOWNVARTYPE;

    return res;
}

int getDataFromArrayAcessIndex(Node* inputNode){
    int ret = -1;

    if (inputNode == NULL){
        return ret;
    }
    else if (inputNode->type == VARIABLENODE){
        if (inputNode->data.variableNode->type == INTVAR){
            ret = getVariableIntValue(getVarIndexByName(inputNode->data.variableNode->name));
        }
        else if (inputNode->data.variableNode->type == FLOATVAR){
            ret = getVariableFloatValue(getVarIndexByName(inputNode->data.variableNode->name));
        }
        else{
            raiseRuntimeErrorMacro(*inputNode->pos, "Unsupported variable type.");
        }
    }
    else if (inputNode->type == NUMBERNODE){
        ret = inputNode->data.numberNode->value;
    }
    else{
        raiseRuntimeErrorMacro(*inputNode->pos, "No return type, maybe not yet added");
    }

    if (ret != -1){
        return ret;
    }
    
    return -1;
}

dynamicVar evalVariable(Node* node){
    variableTypes varType = node->data.variableNode->type;
    char* name = node->data.variableNode->name;
    varStruct tempVar;

    int existingIndex = getVarIndexByName(name);
    if (varType == UNKNOWNVARTYPE && node->data.variableNode->initialise == 0){
        raiseRuntimeErrorMacro(*node->pos, "Unknown variable type.");
    }

    //TODO: remake this, this kinda sucks
    //char* tempArr[] = {"int", "float", "string", "bool", "numArr"};
    //char* type = tempArr[varType];

    int arrayAcess = getDataFromArrayAcessIndex(node->data.variableNode->arrayAcessIndex);

    if (node->data.variableNode->dataFlags.isFuncCall){
        //callFunctionByName(node->data.variableNode->value->data.functionCall->name);

        //int funcIndex = getFuncIndexByName(node->data.variableNode->value->data.functionCall->name);
        //if (g_funcs.items[funcIndex].returnType == UNKNOWNVARTYPE){
        //    //TODO: make this work that it reutrns null-like / ghost value and doesn't change inputs in any way 
        //    raiseRuntimeErrorMacro(*node->data.variableNode->value->pos, "Function is void, can't be used because it returns nothing.");
        //}

        parseFunctionCall_(node->data.variableNode->value);
        
        //printf("%i : %i\n", node->data.variableNode->type, program.funcReturn->varType);

        if (checkCompatibleVarType(node->data.variableNode->type, program.funcReturn->varType, CONVERT) == 0){
            raiseRuntimeErrorMacro(*node->pos, "Function returned incompatible types");
        }

        if (program.funcReturn->varType == FLOATVAR){
            tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = name, .data.floatVal = program.funcReturn->value.floatVar, .intialised = 1, .typedVar = FLOATVAR };
        }
        else if (program.funcReturn->varType == INTVAR){
            tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = name, .data.floatVal = program.funcReturn->value.intVal, .intialised = 1, .typedVar = FLOATVAR };
        }
        else if (program.funcReturn->varType == STRINGVAR){
            tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = name, .data.arrayVar.value.stringValue = program.funcReturn->value.stringVal, .intialised = 1, .typedVar = STRINGVAR };
        }
        else if (program.funcReturn->varType == NUMBERARRAY){
            tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = name, .data.arrayVar.value.numberValue = program.funcReturn->value.numberArrayValue, .intialised = 1, .typedVar = NUMBERARRAY };
        }
        else{
            raiseRuntimeErrorMacro(*node->pos, "Function call type not yet implemented.")
        }
    }
    else if (varType == INTVAR || varType == FLOATVAR){
        binOpResult* value = evalBinOp(node->data.variableNode->value);
        if (value->varType == FLOATVAR){
            //https://stackoverflow.com/questions/570669/checking-if-a-double-or-float-is-nan-in-c
            if (value->value.floatVar != value->value.floatVar){
                raiseRuntimeErrorMacro(*node->pos, "Unknown variable type.");
            }
            tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = name, .data.floatVal = value->value.floatVar, .intialised = 1, .typedVar = FLOATVAR };
        }
        else{
            tempVar = (varStruct){.index = g_vars.count, .type = "int", .name = name, .data.intVal = value->value.intVal, .intialised = 1, .typedVar = FLOATVAR };
        }
        free(value);
    }
    else if (varType == STRINGVAR && arrayAcess == -1){
        //printf("||%s\n", node->data.variableNode->value->data.stringNode->value);
        tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = name, .data.arrayVar.value.stringValue = node->data.variableNode->value->data.stringNode->value, .data.arrayVar.length = node->data.variableNode->value->data.stringNode->length, .intialised = 1, .typedVar = STRINGVAR };
    }
    else if (varType == STRINGVAR && arrayAcess != -1){
        int index = getVarIndexByName(name);
        char* stringVal = getVariableStringValue(index);
        int len = strlen(stringVal);
        char* insVal = node->data.variableNode->value->data.stringNode->value;
        int insLen = strlen(insVal);
        int insertPos = arrayAcess;
        int wholeLen = len + insLen;
        char* str = malloc(wholeLen + 1 - 1); // +1 because '\0' - 1 because deleting the index!
        int destIndex = 0;

        if (insertPos > len) {
            insertPos = len;
        }

        for (int i = 0; i < insertPos; i++) {
            str[destIndex++] = stringVal[i];
        }

        for (int i = 0; i < insLen; i++) {
            str[destIndex++] = insVal[i];
        }

        for (int i = insertPos+1; i < len; i++) {
            str[destIndex++] = stringVal[i];
        }

        str[wholeLen-1] = '\0';

        tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = name, .data.arrayVar.value.stringValue = str, .data.arrayVar.length = wholeLen, .intialised = 1, .typedVar = STRINGVAR };
    }
    else if (varType == NUMBERARRAY && arrayAcess == -1){
        tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = name, .data.arrayVar.value.numberValue = node->data.variableNode->value->data.numberArrayNode->value, .data.arrayVar.length = node->data.variableNode->value->data.numberArrayNode->length, .intialised = 1, .typedVar = NUMBERARRAY };
    }
    else if(varType == NUMBERARRAY && arrayAcess != -1){
        int index = getVarIndexByName(name);
        double* arrayNum = getVariableNumArrayValue(index);
        int len = getVariableNumArrayLength(index);
        double* insVal = node->data.variableNode->value->data.numberArrayNode->value;
        int insLen = node->data.variableNode->value->data.numberArrayNode->length;
        int insertPos = arrayAcess;

        if (insLen == 1){
            arrayNum[insertPos] = *insVal;

            tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = name, .data.arrayVar.value.numberValue = arrayNum, .data.arrayVar.length = len, .intialised = 1, .typedVar = NUMBERARRAY };
        }
        else{
            int wholeLen = len + insLen - 1;  // -1 because deleting the index!
            double* newNumArr = malloc(wholeLen * sizeof(double));
            int destIndex = 0;

            if (insertPos > len) {
                insertPos = len;
            }

            for (int i = 0; i < insertPos; i++) {
                newNumArr[destIndex++] = arrayNum[i];
            }

            for (int i = 0; i < insLen; i++) {
                newNumArr[destIndex++] = insVal[i];
            }

            for (int i = insertPos+1; i < len; i++) {
                newNumArr[destIndex++] = arrayNum[i];
            }

            tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = name, .data.arrayVar.value.numberValue = newNumArr, .data.arrayVar.length = wholeLen, .intialised = 1, .typedVar = NUMBERARRAY };
        }
    }
    else if (node->type == VARIABLENODE){
        if (node->data.variableNode->type == STRUCTTYPE){
            tempVar = (varStruct){.index = g_vars.count, .type = "struct", .name = name, .data.structValues = g_structs.items[getStructGIndex(node->data.variableNode->dataFlags.structType, node->pos->nameSpace, node->pos)].structAttribute, .intialised = 1, .typedVar = STRUCTTYPE };
        }
        else{
            raiseRuntimeErrorMacro(*node->pos, "Var type of a variable could not be parsed.");
        }
    }
    else{
        //printf("%i", node->type);
        raiseRuntimeErrorMacro(*node->pos, "Variable could not be parsed.");
    }

    if (existingIndex >= 0){
        //printf("existingIndex: %i (count: %i)\n", existingIndex, g_vars.count);
        tempVar.index = existingIndex;
        g_vars.items[existingIndex] = tempVar;
        return g_vars;
    }

    DYN_PUSH(tempVar, g_vars);
    return g_vars;
}

gotoStruct createNewGoto(char* name){
    return (gotoStruct){.index = g_gotos.count, .intialised = 1, .name = name};
}

dynamicGoto parseGotoNode(Node* node, dynamicGoto dg){
    //printf("%s\n", node->data.gotoNode->name);
    DYN_PUSH(createNewGoto(node->data.gotoNode->name), dg);
    return dg;
}

int isGotoIncialised(char* name, dynamicGoto* dg){
    for (int i = 0; i < dg->count; i++){
        //printf("%s, %s\n", dg->items[i].name, name);
        if (strcmp(dg->items[i].name, name) == 0){
            return i;
        }
    }

    return -1;
}

int parseGotoNameNode(Node* node, dynamicGoto* dg, Node* ast){
    if (isGotoIncialised(node->data.gotoNode->name, dg) == -1){
        raiseRuntimeErrorMacro(*node->pos, "Unknown goto name call.");
    }

    binOpResult* res = evalBinOp(node->data.gotoNode->binOpNode);
    float cond;
    if (res->varType == INTVAR){
        cond = res->value.intVal;
    }
    else if (res->varType == FLOATVAR){
        cond = res->value.floatVar;
    }
    else{
        raiseRuntimeErrorMacro(*node->pos, "Incorrect var type in goto.");
    }
    free(res);

    if (!cond){
        return -1;
    }

    for (size_t i = 0; i < ast->data.programNode->nodes.count; i++){
        Node* node_ = ast->data.programNode->nodes.items[i];
        switch (node_->type) {
            case GOTOIDENTIFIER:
                if (strcmp(node_->data.gotoIdefier->name, node->data.gotoIdefier->name) == 0){
                    return i;
                }
                break;
            default:
                break;
        }
    }

    raiseRuntimeErrorMacro(*node->pos, "This should not happen. GOTO");
}

dynamicGoto prescanForGotos(Node* wholeAst, dynamicGoto dg){
    for (size_t i = 0; i < wholeAst->data.programNode->nodes.count; i++){        
        Node* node = wholeAst->data.programNode->nodes.items[i];
        switch (node->type) {
            case GOTONODE:
                dg = parseGotoNode(node, dg);
                break;
            default:
                break;
        }
    }

    return dg;
}

void parseCondition_(Node* node){
    binOpResult* res = evalBinOp(node->data.condition->binOpNode);
    if (res->value.floatVar){
        parse(node->data.condition->codeBlock);
    }
    else if (node->data.condition->alternative != NULL){
        parseCondition_(node->data.condition->alternative);
    }
    free(res);
}

void parseFunction(Node* node){
    if (getFuncIndexByName(node->data.function->name, node->data.function->namespace) != -1){
        raiseRuntimeErrorMacro(*node->pos, "Function intialisation twice.");
    }

    dynamicNode input = {0,0,0};

    for (size_t i = 0; i < node->data.function->inputs.count; i++){
        DYN_PUSH(node->data.function->inputs.items[i], input);
    }

    funcStruct tempFunc = {.index = g_funcs.count, .name = node->data.function->name, .initialised = NOTLOWLEVER, .codeBlock = node->data.function->codeBlock, .funcType = 0, .inputs = input, .returnType = node->data.function->returnType, .nameSpace = node->data.function->namespace, .publicity = node->data.function->publicity};
    DYN_PUSH(tempFunc, g_funcs);
}

void parseLoopNode(Node *node){
    program.isBreak = 0;
    program.isContinue = 0;

    if (node->data.loopNode->loopType == WHILE){
        program.isInLoop = 1;

        binOpResult* res = evalBinOp(node->data.loopNode->binOpNode);
        while (res->value.floatVar){
            program.isContinue = 0;
            free(res);
            parse(node->data.loopNode->codeBlock);
            res = evalBinOp(node->data.loopNode->binOpNode);

            if (program.isBreak){
                break;
            }
        }
        free(res);

        program.isInLoop = 0;
    }
    else if (node->data.loopNode->loopType == FOR){
        program.isInLoop = 1;

        parseGeneric(node->data.loopNode->init);
        
        //TODO: can this be int?
        binOpResult* res = evalBinOp(node->data.loopNode->binOpNode);
        while (res->value.floatVar){
            program.isContinue = 0;
            free(res);
            parse(node->data.loopNode->codeBlock);
            parseGeneric(node->data.loopNode->endStatement);
            res = evalBinOp(node->data.loopNode->binOpNode);
            
            if (program.isBreak){
                break;
            }
        }
        
        free(res);

        program.isInLoop = 0;
    }
}

void parseFunctionCall_(Node* node){
    int index = getFuncIndexByName(node->data.functionCall->name, node->data.functionCall->namespace);
    if (index == -1){
        raiseRuntimeErrorMacro(*node->pos, "Can't call uninitialised functions.");
    }

    if (node->data.functionCall->inputs.count > g_funcs.items[index].inputs.count){
        raiseRuntimeErrorMacro(*node->pos, "Too much inputs were inputed into the function.");
    }
    else if (node->data.functionCall->inputs.count < g_funcs.items[index].inputs.count){
        raiseRuntimeErrorMacro(*node->pos, "Too little inputs were inputed into the function.");
    }

    dynamicVar l_vars = {0,0,0};

    for (size_t i = 0; i < node->data.functionCall->inputs.count; i++){
        varStruct tempVar;
        if (node->data.functionCall->inputs.items[i]->type == NUMBERNODE){
            float val = node->data.functionCall->inputs.items[i]->data.numberNode->value;
            if (node->data.functionCall->inputs.items[i]->arbitraryData.isNegation == 1){
                val = !val;
            }
            tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = val, .intialised = 1, .typedVar = FLOATVAR };
        }
        else if (node->data.functionCall->inputs.items[i]->type == VARIABLENODE){
            if (g_funcs.items[index].inputs.items[i]->data.variableNode->type == INTVAR || g_funcs.items[index].inputs.items[i]->data.variableNode->type == FLOATVAR || g_funcs.items[index].inputs.items[i]->data.variableNode->type == BOOLVAR){
                binOpResult* res = evalBinOp(node->data.functionCall->inputs.items[i]);
                if (res->varType == FLOATVAR){
                    tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = res->value.floatVar, .intialised = 1, .typedVar = FLOATVAR };
                }
                else if (res->varType == INTVAR){
                    tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = res->value.intVal, .intialised = 1, .typedVar = FLOATVAR };
                }
                else if (res->varType == NUMBERARRAY){
                    tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.numberValue = res->value.numberArrayValue, .data.arrayVar.length = res->arbitraryData.lenght, .intialised = 1, .typedVar = NUMBERARRAY };
                }
                else{
                    printf("TEMP ERR");
                    exit(1);
                }
                free(res);
            }
            else if (g_funcs.items[index].inputs.items[i]->data.variableNode->type == STRINGVAR){
                char* value = getVariableStringValue(getVarIndexByName(node->data.functionCall->inputs.items[i]->data.variableNode->name));
                tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.stringValue = value, .data.arrayVar.length = strlen(value), .intialised = 1, .typedVar = STRINGVAR };
            }
            else if (g_funcs.items[index].inputs.items[i]->data.variableNode->type == UNKNOWNVARTYPE){
                int index = getVarIndexByName(node->data.functionCall->inputs.items[i]->data.variableNode->name);
                if (g_vars.items[index].typedVar == INTVAR){
                    double value = getVariableIntValue(index);
                    tempVar = (varStruct){.index = g_vars.count, .type = "int", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.intVal = value, .intialised = 1, .typedVar = INTVAR };
                }
                else if (g_vars.items[index].typedVar == FLOATVAR){
                    double value = getVariableFloatValue(index);
                    tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = value, .intialised = 1, .typedVar = FLOATVAR };
                }
                else if (g_vars.items[index].typedVar == STRINGVAR){
                    char* valueOrig = getVariableStringValue(getVarIndexByName(node->data.functionCall->inputs.items[i]->data.variableNode->name));
                    char* value = strdup(valueOrig);
                    int index_ = getVarIndexByName(node->data.functionCall->inputs.items[i]->data.variableNode->lastIndex);

                    if (index_ != -1){
                        if (g_vars.items[index_].typedVar == FLOATVAR){
                            index_ = getVariableFloatValue(index_);
                        }
                        else if (g_vars.items[index_].typedVar == INTVAR){
                            index_ = getVariableIntValue(index_);
                        }
                        else{
                            raiseRuntimeErrorMacro(*node->pos, "Incorrect var type.");
                        }
                    }
                    
                    //printf("INDEX : %i (max: %i ; %s)\n", index_, strlen(valueOrig), valueOrig);
                    if (index_ >= 0){
                        if (index_ >= strlen(valueOrig)){
                            //not sure when this happen?
                            //TODO: test

                            printf("TOOD: RAISE ERROR, NOT CORRECT INDEX : %i (max: %li ; %s)\n", index_, strlen(valueOrig), valueOrig);
                            exit(1);
                        }
                        char* buf = malloc(sizeof(char)*2);
                        buf[0] = value[index_];
                        buf[1] = '\0';
                        value = buf;
                    }

                    tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.stringValue = value, .data.arrayVar.length = strlen(value), .intialised = 1, .typedVar = STRINGVAR };
                }
                else if (g_vars.items[index].typedVar == NUMBERARRAY){
                    int indexArr = getIndexFromInput(node->data.functionCall->inputs.items[i]->data.variableNode->lastIndex);

                    if (index == -1){
                        raiseRuntimeErrorMacro(*node->pos, "Inline array declaration not implemented yet.");
                    }
                    double* value = getVariableNumArrayValue(index);
                    if (indexArr != -1){
                        value = &value[indexArr];
                        tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = *value, .intialised = 1, .typedVar = FLOATVAR };
                    }
                    else{
                        tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.numberValue = value, .data.arrayVar.length = getVariableNumArrayLength(index), .intialised = 1, .typedVar = NUMBERARRAY };
                    }
                    
                    //if (indexArr == -1){
                    //    double* value = getVariableNumArrayValue(index_);
                    //    tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.numberValue = value, .data.arrayVar.length = getVariableNumArrayLength(index_), .intialised = 1, .typedVar = NUMBERARRAY };
                    //}
                    //else{
                    //    int indexInArrayFromVal;
                    //    if (g_vars.items[indexArr].typedVar == INTVAR){
                    //        indexInArrayFromVal = getVariableIntValue(indexArr);
                    //    }
                    //    else if (g_vars.items[indexArr].typedVar == FLOATVAR){
                    //        indexInArrayFromVal = getVariableFloatValue(indexArr);
                    //    }
                    //    else{
                    //        printf("TODO: ADD ERROR, incorrect type of var array num (%li, ix: %i), type %li", indexArr, index, g_vars.items[indexArr].typedVar);
                    //        exit(1);
                    //    }
                    //    
                    //    tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = value[indexInArrayFromVal], .intialised = 1, .typedVar = FLOATVAR };
                    //}
                }
                else{
                    raiseRuntimeErrorMacro(*node->pos, "Incorrect binary operator return.");
                } 
            }
            else{
                raiseRuntimeErrorMacro(*node->pos, "Incorrect var type while parsing function call, need implementation.");
            }
        }
        else if (node->data.functionCall->inputs.items[i]->type == BINOPNODE){
            binOpResult* res = evalBinOp(node->data.functionCall->inputs.items[i]);
            if (res->varType == FLOATVAR)
                tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = res->value.floatVar, .intialised = 1, .typedVar = FLOATVAR };
            else if (res->varType == STRINGVAR){
                char* value = res->value.stringVal;
                tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.stringValue = value, .data.arrayVar.length = strlen(value), .intialised = 1, .typedVar = STRINGVAR };
            }

            free(res);
        }
        else if (node->data.functionCall->inputs.items[i]->type == STRINGNODE){
            char* value = node->data.functionCall->inputs.items[i]->data.stringNode->value;
            tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.stringValue = value, .data.arrayVar.length = strlen(value), .intialised = 1, .typedVar = STRINGVAR };
        }
        else if(node->data.functionCall->inputs.items[i]->type == NUMBERARRAYNODE){
            tempVar = (varStruct){.index = g_vars.count, .type = "numArr", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.numberValue = node->data.functionCall->inputs.items[i]->data.numberArrayNode->value, .data.arrayVar.length = node->data.functionCall->inputs.items[i]->data.numberArrayNode->length, .intialised = 1, .typedVar = NUMBERARRAY };
        }
        else if (node->data.functionCall->inputs.items[i]->type == MAYBENODE){
            tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = generateRandomMaybeNode(), .intialised = 1, .typedVar = FLOATVAR };
        }
        else if (node->data.functionCall->inputs.items[i]->type == ENUMACESS){
            enumAccessNode* ref = node->data.functionCall->inputs.items[i]->data.enumAccessNode;
            enumResult enumRes = getEnumValue(ref->namespace, ref->enumName, ref->accessorName, node->data.functionCall->inputs.items[i]->pos);
            
            if (enumRes.variableType == FLOATVAR){
                tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = enumRes.result.doubleVal, .intialised = 1, .typedVar = FLOATVAR };
            }
            else if (enumRes.variableType == STRINGVAR){
                tempVar = (varStruct){.index = g_vars.count, .type = "string", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.arrayVar.value.stringValue = enumRes.result.strVal, .data.arrayVar.length = strlen(enumRes.result.strVal), .intialised = 1, .typedVar = STRINGVAR };
            }
        }
        else if (node->data.functionCall->inputs.items[i]->type == STRUCTACCESS) {
            structAccessNode* ref = node->data.functionCall->inputs.items[i]->data.structAccessNode;
            varStruct* varRef = &g_vars.items[getVarIndexByName(ref->variableName)];
            int structRefIndex = -1;

            for (int j = 0; j < varRef->data.structValues.count; j++){
                //printf("%s ", ref->variableName);
                if (strcmp(varRef->data.structValues.items[j]->data.variableNode->name, ref->structMemberName) == 0){
                    structRefIndex = j;
                    break;
                }
            }

            if (structRefIndex == -1){
                raiseRuntimeErrorMacro(*node->pos, "Incorrect type var while parsing function call");
            }

            if (varRef->data.structValues.items[structRefIndex]->data.variableNode->type == FLOATVAR){
                tempVar = (varStruct){.index = g_vars.count, .type = "float", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = varRef->data.structValues.items[structRefIndex]->data.variableNode->value->data.numberNode->value, .intialised = 1, .typedVar = FLOATVAR };
            }
            else if (varRef->data.structValues.items[structRefIndex]->data.variableNode->type == INTVAR){
                tempVar = (varStruct){.index = g_vars.count, .type = "int", .name = g_funcs.items[index].inputs.items[i]->data.variableNode->name, .data.floatVal = varRef->data.structValues.items[structRefIndex]->data.variableNode->value->data.numberNode->value, .intialised = 1, .typedVar = FLOATVAR };
            }
            else{
                printf("%i", varRef->data.structValues.items[structRefIndex]->data.variableNode->type);
                raiseRuntimeErrorMacro(*node->pos, "Func call struct var type not implemented");
            }
        }
        else{
            printf("%i\n", node->data.functionCall->inputs.items[i]->type);
            raiseRuntimeErrorMacro(*node->pos, "Incorrect var type while parsing function call, implementation needed.");
        }

        int _inx = getVarIndexByName(tempVar.name);
        if (_inx != -1){
            DYN_PUSH(g_vars.items[_inx], l_vars);
            g_vars.items[_inx] = tempVar;
            g_vars.items[_inx].index = _inx;
        } else {
            tempVar.index = g_vars.count;
            DYN_PUSH(tempVar, g_vars);
        }

        if (!checkCompatibleVarType(tempVar.typedVar, g_funcs.items[index].inputs.items[i]->data.variableNode->type, FCALL)){
            raiseRuntimeErrorMacro(*node->pos, "Incorrect function call type.");
            //printf("%i : %i\n", tempVar.typedVar, g_funcs.items[index].inputs.items[i]->data.variableNode->type);
            //printf("TODO: RAISE ERROR, INCORRECT CALL FUNCTION TYPE");
            //exit(1);
        }

        DYN_ARR_FREE(l_vars);
    }

    program.stack.trace[program.stack.currentFuncIndex].name = node->data.functionCall->name;
    program.stack.currentFuncIndex += 1;

    if (g_funcs.items[index].funcType != NOTLOWLEVER){
        callLowLevelFunc(index, node);
    }
    else{
        callFunctionByName(node->data.functionCall->name, node->data.functionCall->namespace, node->pos);
    }

    for (size_t i = 0; i < l_vars.count; i++){
        //This does something like local vars (not really) and "flushes" the value
        int _inx = getVarIndexByName(l_vars.items[i].name);
        g_vars.items[_inx] = l_vars.items[i];
    }

    //HOLY THIS SUCKS!

    if (node->data.functionCall->nextCall != NULL){
        //printf("NEXT CALL\n");
        int inx__ = getFuncIndexByName(node->data.functionCall->nextCall->data.functionCall->name, node->data.functionCall->nextCall->data.functionCall->namespace);

        //printf("%s\n", g_funcs.items[inx__].name);

        variableTypes funcRetType = g_funcs.items[inx__].returnType;

        if (funcRetType == UNKNOWNVARTYPE){
            raiseRuntimeErrorMacro(*node->pos, "Void can't return anything, variable can't be equal to nothing.");
        }

        if (g_funcs.items[inx__].inputs.count > 0){
            if (program.funcReturn->varType == FLOATVAR){
                if (node->data.functionCall->nextCall->data.functionCall->inputs.count == 0){
                    node->data.functionCall->nextCall->data.functionCall->inputs = (dynamicNode){0,0,0};
                    DYN_PUSH(createNode(), node->data.functionCall->nextCall->data.functionCall->inputs)
                    node->data.functionCall->nextCall->data.functionCall->inputs.items[0]->type = NUMBERNODE;
                    node->data.functionCall->nextCall->data.functionCall->inputs.items[0]->pos = copyPos(node->data.functionCall->nextCall->pos);
                    node->data.functionCall->nextCall->data.functionCall->inputs.items[0]->data.numberNode = malloc(sizeof(NUMBERNODE));
                    node->data.functionCall->nextCall->data.functionCall->inputs.items[0]->data.numberNode->value = program.funcReturn->value.floatVar;
                }
                else{
                    dynamicNode inputNodes = {0,0,0};

                    Node* currentInput = createNode();
                    currentInput->type = NUMBERNODE;
                    currentInput->pos = copyPos(node->data.functionCall->nextCall->pos);
                    currentInput->data.numberNode = malloc(sizeof(NUMBERNODE));
                    currentInput->data.numberNode->value = program.funcReturn->value.floatVar;

                    DYN_PUSH(currentInput, inputNodes)

                    for (size_t posIndex = 0; posIndex < node->data.functionCall->nextCall->data.functionCall->inputs.count; posIndex++){
                        DYN_PUSH(node->data.functionCall->nextCall->data.functionCall->inputs.items[posIndex], inputNodes);
                    }

                    node->data.functionCall->nextCall->data.functionCall->inputs.count = inputNodes.count;
                    node->data.functionCall->nextCall->data.functionCall->inputs.items = inputNodes.items;
                    node->data.functionCall->nextCall->data.functionCall->inputs.size = inputNodes.size;

                }
            }
            else if (program.funcReturn->varType == INTVAR){
                node->data.functionCall->nextCall->data.functionCall->inputs.items[0]->data.numberNode->value = program.funcReturn->value.intVal;
            }
            else if (program.funcReturn->varType == NULLVAR){
                //pass
            }
            else{
                raiseRuntimeErrorMacro(*node->data.functionCall->nextCall->pos, "Temp func call error");
            }
        }

        parseFunctionCall_(node->data.functionCall->nextCall);
    }

    program.stack.trace[program.stack.currentFuncIndex].name = NULL;
    program.stack.currentFuncIndex -= 1;
}

void parseStructAccess(Node* node){
    int index = getVarIndexByName(node->data.structAccessNode->variableName);
    if (index == -1){
        raiseRuntimeErrorMacro(*node->pos, "Variable not found");
    }

    varStruct* ref = &g_vars.items[index];
    
    for (int i = 0; i < ref->data.structValues.count ; i++){
        if (strcmp(node->data.structAccessNode->structMemberName, ref->data.structValues.items[i]->data.variableNode->name) == 0){
            
            if (checkCompatibleVarType(node->data.structAccessNode->varType, ref->data.structValues.items[i]->data.variableNode->type, CONVERT)){
                if (ref->data.structValues.items[i]->data.variableNode->type == INTVAR || ref->data.structValues.items[i]->data.variableNode->type == FLOATVAR){
                    ref->data.structValues.items[i]->data.variableNode->value->data.numberNode->value = node->data.structAccessNode->addValue.numericValue;
                    return;
                }
                else if (ref->data.structValues.items[i]->data.variableNode->type == STRINGVAR) {
                    ref->data.structValues.items[i]->data.variableNode->value->data.stringNode->value = node->data.structAccessNode->addValue.stringvalue;
                    ref->data.structValues.items[i]->data.variableNode->value->data.stringNode->length = strlen(ref->data.structValues.items[i]->data.variableNode->value->data.stringNode->value);
                    return;
                }
                else {
                    raiseRuntimeErrorMacro(*node->pos, "struct access was not parsed correctly (convert passed)");
                }
            }
            else if (node->data.structAccessNode->varType == BINOP){
                binOpResult* res = evalBinOp(node->data.structAccessNode->addValue.binaryOperator);
                if (res->varType == INTVAR || res->varType == FLOATVAR){
                    double value = (res->varType == INTVAR) ? res->value.intVal : (res->varType == FLOATVAR) ? res->value.floatVar : 0;

                    if (checkCompatibleVarType(res->varType, ref->data.structValues.items[i]->data.variableNode->type, CONVERT)){
                        free(res);
                        ref->data.structValues.items[i]->data.variableNode->value->data.numberNode->value = value;
                        return;
                    }
                    else {
                        raiseRuntimeErrorMacro(*node->pos, "struct access was not parsed correctly (binop)");
                    }
                }
            }

        }
    }

    raiseRuntimeErrorMacro(*node->pos, "struct access was not parsed correctly");
}

void parseEnumCreation(Node* node){
    enumStruct enumCreation = (enumStruct){.name = node->data.enumTypeNode->enumName, .namespace = node->data.enumTypeNode->namespace, .enumValues = node->data.enumTypeNode->enumValues};
    DYN_PUSH(enumCreation, g_enums);
}

void parseContinue(){
    program.isContinue = 1;
}

void parseBreak(){
    program.isBreak = 1;
}

void parseExitNode(){
    printf("Exiting.\n");
    exit(0);
}

void parseStructCreation(Node* node){
    structStruct stru = {.name = node->data.structTypeNode->structName, .namespace = node->data.structTypeNode->namespace, .structAttribute = node->data.structTypeNode->structAttribute};
    DYN_PUSH(stru, g_structs);
}

Node* astToNode(Node* ast){
    return &(Node){.type = ast->type, .data = ast->data};
}

void parseGeneric(Node* node){
    //printf("%i\n", node->type);
    switch (node->type) {
        case BINOPNODE:
            /*printf("BINOPNODE\n");*/
            //printf("%f\n", evalBinOp(node));
            free(evalBinOp(node)); //this is correct no?
            break;
        case VARIABLENODE:
            /*printf("VARIABLENODE\n");*/
            g_vars = evalVariable(node);
            break;
        case GOTOIDENTIFIER:
            /*printf("GOTOIDENTIFIER\n");*/
            g_gotos = parseGotoNode(node, g_gotos);
            break;
        case CONDITION:
            /*printf("CONDITION\n");*/
            parseCondition_(node);
            break;
        case FUNCTION:
            /*printf("FUNCTION\n");*/
            parseFunction(node);
            //printf("%i\n", i);
            break;
        case FUNCTIONCALL:
            /*printf("FUNCTIONCALL\n");*/
            parseFunctionCall_(node);
            break;
        case LOOPNODE:
            /*printf("LOOPNODE\n");*/
            parseLoopNode(node);
            break;
        case ENUMCREATE:
            parseEnumCreation(node);
            break;
        case EXITNODE:
            parseExitNode();
            break;
        case STRUCTACCESS:
            parseStructAccess(node);
            break;
        case STRUCTCREATE:
            parseStructCreation(node);
            break;
        case CONTINUE:
            parseContinue();
            break;
        case BREAK:
            parseBreak();
            break;
        default:
            if (DEBUG_MODE){
                printf("%i\n", node->type);
            }
            raiseRuntimeErrorMacro(*node->pos, "Node type was incorrect, maybe not implemented?");
            break;
    }
}

void writeOutTypesDebug(Node* ast){
    for (size_t i = 0; i < ast->data.programNode->nodes.count; i++){
        printf("NodeType: %i\n", ast->data.programNode->nodes.items[i]->type);
    }
}

void parse(Node* ast){
    for (size_t i = 0; i < ast->data.programNode->nodes.count; i++){
        program.nodePos = i;
        Node* node = ast->data.programNode->nodes.items[i];

        if (program.isInLoop && (program.isBreak || program.isContinue)){
            return;
        }

        //printf("nodeType: %li\n", node->type);
        if (node->type == GOTONODE){
            int temp = parseGotoNameNode(node, &g_gotos, ast);
            if (temp != -1){
                i = temp-1;
            }
        }
        else if (node->type == RETRUNNODE){
            program.funcReturn = evalBinOp(node->data.nodeRetun->binOpNode);
            return;
        }
        else{
            parseGeneric(node);
        }
    }
}


void entryPointParser(Node* ast){
    if (DEBUG_MODE){
        writeOutTypesDebug(ast);
    }

    program.stack.trace[0].name = "__main__";
    program.stack.currentFuncIndex++;

    //TODO: this might be problem? g_gotos will have duplicit values if codeblock?
    g_gotos = prescanForGotos(ast, g_gotos);

    parse(ast);
    endParserTime();

    free(program.funcReturn);
    //TODO: Where to put this? This breaks tests!
    //printOutTimes();
}
