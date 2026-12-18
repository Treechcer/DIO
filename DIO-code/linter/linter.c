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

dynamicFile g_warnings = {0,0,0};

//I want to make "smart linter", meaning I have to executer lexer and AST, meaning I have to get file input

void newWarninig(char* fName, warningNames warningType, char* text, Position pos, int setAgain){
    int index = -1;
    for (int i = 0; i < g_warnings.count; i++){
        if (strcmp(g_warnings.items[i].file, fName) == 0){
            index = i;
            break;
        }
    }

    if (index == -1){
        fileWarnings fWarn;
        fWarn.file = fName;
        fWarn.errors = (dynamicLintError){0, 0, 0};

        lintError LE;
        LE.text = text;
        LE.pos = pos;
        LE.isSet = true;
        LE.warnType = warningType;

        DYN_PUSH(LE, fWarn.errors)
        DYN_PUSH(fWarn, g_warnings)
    }
    else{
        int indexAcessor = -1;

        for (int j = 0; j < g_warnings.items[index].errors.count; j++){
            if (g_warnings.items[index].errors.items[j].warnType == warningType){
                indexAcessor = j;
                break;
            }
        }

        if (setAgain == 1 && indexAcessor != -1){
            g_warnings.items[index].errors.items[indexAcessor].text = text;
            g_warnings.items[index].errors.items[indexAcessor].pos = pos;
        }
        else if (indexAcessor == -1){
            lintError LE;

            LE.text = text;
            LE.pos = pos;
            LE.isSet = true;

            DYN_PUSH(LE, g_warnings.items[index].errors)
        }
    }
}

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
    int NONAMESPACE = getNamespaceMap("");
    //printf("/%s /%s /%s\n", namespaceNameFromIndex(0), namespaceNameFromIndex(1), namespaceNameFromIndex(2));
    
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
    
        //TODO: Stanadartise the name to just "something" from "something.dio"

        //printf("%s\n", tok.pos.file);
        //printf("%i = %i\n", tok.pos.nameSpace, STDNAMESPACENUM);
        if (tok.pos.nameSpace == STDNAMESPACENUM || tok.pos.nameSpace == NONAMESPACE){
            newWarninig(tok.pos.file, STDNAMESPACE, "FILE USES THE STD NAMESPACE", tok.pos, 0);
            //raiseWarningMacro(tok.pos, "You should change your namespace");
        }

        if (strcmp(namespaceNameFromIndex(tok.pos.nameSpace), lastFileName) != 0 && tok.identifier != END){
            newWarninig(tok.pos.file, INCORRECTNAMESPACE, "FILE DOES NOT USE NAMESPACE SAME AS FILENAME", tok.pos, 0);
            //raiseWarningMacro(tok.pos, "Namespace is not same as filename");
        }
    }

}

void writeLinterOut(){
    for (int i = 0; i < g_warnings.count; i++){
        for (int j = 0; j < g_warnings.items[i].errors.count; j++){
            if (g_warnings.items[i].errors.items[j].isSet){
                raiseWarningMacro(g_warnings.items[i].errors.items[j].pos, g_warnings.items[i].errors.items[j].text);
            }
        }
    }
}

void fixFiles(){
    for (int i = 0; i < g_warnings.count; i++){
        for (int j = 0; j < g_warnings.items[i].errors.count; j++){
            switch (g_warnings.items[i].errors.items[j].warnType) {
                case STDNAMESPACE:
                case INCORRECTNAMESPACE:
                    fileReadReturn before = readFile(g_warnings.items[i].file);

                    FILE *fptr;
                    fptr = fopen(g_warnings.items[i].file, "w");
                    fprintf(fptr, "#namespace ");
                    fprintf(fptr, getNameFromFile(g_warnings.items[i].file));
                    fprintf(fptr, &(char){'\n'});
                    fprintf(fptr, before.content);

                    
                    fclose(fptr); 
                    break;
            }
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
    toks = lex(code, fileName, lex(getSTD(), "STDlib.dio", toks, 0, "STD", 0), 0, "", 0);

    checkNamespaces(toks);


    writeLinterOut();

    //this should be done trough input

    fixFiles();
}