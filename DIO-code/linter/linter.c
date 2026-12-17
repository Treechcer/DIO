#include <stdio.h>
#include <string.h>
#include <stdio.h> 
#include <libgen.h>
#ifdef _WIN32
    #include <direct.h>
#else
    #include <unistd.h>
#endif
#include "../interpreter/lexer.h"
#include "../interpreter/ast.h"
#include "../interpreter/token.h"
#include "../libraries/helper_functions.h"
#include "../libraries/errors.h"
#include "../libraries/data/STD.h"
#include "linter.h"

dynamicFileWarning g_warnings = {0,0,0};

//I want to make "smart linter", meaning I have to executer lexer and AST, meaning I have to get file input

int getFileErrorIndex(char* filename, LintWarnType warnType){
    for (int i = 0; i < g_warnings.count; i++){
        if (strcmp(g_warnings.items[i].pos.file, filename) == 0 && (g_warnings.items[i].type == warnType || warnType == NOFIND)){
            return i;
        }
    }

    return -1;
}

/*
void addNewLintError(char* filename, LintWarnType warnType){
    int index = getFileErrorIndex(filename, warnType);
    if (index != -1){
        g_warnings.items[index].
    }
}
*/

char* getNameFromFile(char* file){
    char* bName = basename(file);
    int dotIndex = 0;

    for (int i = 0; i < strlen(bName); i++){
        if (bName[i] == '.'){
            dotIndex = i;
        }
    }

    char* fileName = malloc(dotIndex * sizeof(char));

    for (int i = 0; i < (dotIndex); i++){
        fileName[i] = bName[i];
    }
    fileName[dotIndex] = '\0';

    return fileName;
}

void checkNamespaces(dynamicToken toks){
    //check for correct namespaces (1 file, 1 namespace, no file is in STD)

    int STDNAMESPACENUM = getNamespaceMap("STD");
    
    //TODO: Limit this once per file, add input switch to fix the files (add new files per namespace named as namespace, etc.) 
    char* lastFileName = toks.items[0].pos.file;

    for (int i = 0; i < toks.count; i++){
        Token tok = toks.items[i];

        if (strcmp(tok.pos.file, "STDlib.dio") == 0){
            continue;
        }

        if (!strcmp(tok.pos.file, lastFileName) == 0){
            lastFileName = getNameFromFile(tok.pos.file);
        }
        
        //printf("%s\n", tok.pos.file);
        //printf("%i = %i\n", tok.pos.nameSpace, STDNAMESPACENUM);
        if (tok.pos.nameSpace == STDNAMESPACENUM){
            raiseWarningMacro(tok.pos, "You should change your namespace");
        }

        //TODO: Stanadartise the name to just "something" from "something.dio"

        if (strcmp(namespaceNameFromIndex(tok.pos.nameSpace), lastFileName) != 0 && tok.identifier != END){
            raiseWarningMacro(tok.pos, "Namespace is not same as filename");
        }
    }

}

void runLinter(char* fileName){
    char *dir_copy = strdup(fileName);
    chdir(dirname(dir_copy));

    char *base_copy = strdup(fileName);
    char *realName = basename(base_copy);
    fileReadReturn mainFile = readFile(realName);
    if (mainFile.exists == 0){
        Position pos = (Position){.line = 0, .start = 0, .end = 0, .file = ""};
        raiseErrorMacro(pos, "File not found.");
    }

    char code[mainFile.size + 3];
    strcpy(code, mainFile.content);
    strcat(code, "\n>>");

    dynamicToken toks = {0,0,0};
    toks = lex(code, fileName, lex(getSTD(), "STDlib.dio", toks, 0, "STD"), 0, "");

    checkNamespaces(toks);
}