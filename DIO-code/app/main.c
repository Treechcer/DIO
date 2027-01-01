#include <string.h>
#include <stdlib.h>
#include <time.h>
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
#include "../interpreter/parser.h"
#include "./input_args.h"
#include "../STD-lib/STD.h"
#include "../libraries/helper_functions.h"
#include "../libraries/errors.h"
#include "../libraries/data/globals.h"
#include "./repl.h"
#include "./app_info.h"
#include "../linter/linter.h"

Node* createInput(char* name, variableTypes type){
    Node* input = createNode();
    input->type = VARIABLENODE;
    input->data.variableNode = malloc(sizeof(variableNode));
    input->data.variableNode->initialise = 1;
    input->data.variableNode->name = name;
    input->data.variableNode->type = type;
    input->data.variableNode->value = NULL;

    return input;
}

void initLowLevelFuncs(){
    dynamicNode inputs = {0,0,0};
    DYN_PUSH(createInput("a", UNKNOWNVARTYPE), inputs);
    createLowLevelFunc("out", inputs, UNKNOWNVARTYPE, OUT, "STD");
    
    inputs = (dynamicNode){0,0,0};
    DYN_PUSH(createInput("a", STRINGVAR), inputs);
    createLowLevelFunc("exec", inputs, UNKNOWNVARTYPE, EXEC, "STD");

    inputs = (dynamicNode){0,0,0};
    DYN_PUSH(createInput("a", STRINGVAR), inputs);
    createLowLevelFunc("warning", inputs, UNKNOWNVARTYPE, WARNING, "STD");

    inputs = (dynamicNode){0,0,0};
    DYN_PUSH(createInput("a", STRINGVAR), inputs);
    createLowLevelFunc("error", inputs, UNKNOWNVARTYPE, ERROR, "STD");

    inputs = (dynamicNode){0,0,0};
    DYN_PUSH(createInput("a", UNKNOWNVARTYPE), inputs);
    createLowLevelFunc("length", inputs, INTVAR, LENGTH, "STD");

    inputs = (dynamicNode){0,0,0};
    DYN_PUSH(createInput("a", STRINGVAR), inputs);
    createLowLevelFunc("input", inputs, STRINGVAR, INPUT, "STD");

    inputs = (dynamicNode){0,0,0};
    DYN_PUSH(createInput("a", UNKNOWNVARTYPE), inputs);
    createLowLevelFunc("type", inputs, STRINGVAR, TYPE, "STD");

    inputs = (dynamicNode){0,0,0};
    createLowLevelFunc("exit", inputs, STRINGVAR, EXIT, "STD");
}

int main(int argc, char **argv){
    //Init values
    initAppInfo();

    //BUILD INPUTS!!

    int fileArgIndex = registerArg(STRINGPUT, "file", 0, "", ' ');
    int arbitraryCodeExecuteArgIndex = registerArg(STRINGPUT, "execute", 0, "", ' ');
    int debugModeIndex = registerArg(BOOLEAN, "debug", 0, "false", ' '); //this switches to true, even though it's named default value??
    int appInfoIndex = registerArg(BOOLEAN, "appInfo", 0, "false", ' ');
    int versionIndex = registerArg(BOOLEAN, "version", 0, "false", ' ');
    int timePrintIndex = registerArg(BOOLEAN, "time", 0, "false", ' ');
    int linterIndex = registerArg(BOOLEAN, "linter", 0, "false", ' ');

    //CHECK INPUTS!
    checkInuts(argc, argv);

    DEBUG_MODE = strcmp(getvalueByIndex(debugModeIndex), "true") == 0;
    int appInfoShow = strcmp(getvalueByIndex(appInfoIndex), "true") == 0;
    int version = strcmp(getvalueByIndex(versionIndex), "true") == 0;
    int linter = strcmp(getvalueByIndex(linterIndex), "true") == 0;
    TIME_PRINT = strcmp(getvalueByIndex(timePrintIndex), "true") == 0;

    srand(time(NULL)); //for pseudo random Num

    //get file
    char* filePath = getvalueByIndex(fileArgIndex);
    char* arbitraryCodeExecute = getvalueByIndex(arbitraryCodeExecuteArgIndex);

    if (version){
        printf("%s v%s", getAppInfo().platform, getAppInfo().version);
        return 0;
    }

    if (appInfoShow || DEBUG_MODE){
        getAppInfoOut();
    }

    if (linter){
        if (filePath == NULL || strlen(filePath) == 0){
            raiseErrorMacro(createPosition(0, 0, 1, filePath, ""), "No file provided");
        }

        runLinter(filePath);
        return 0;
    }

    if (strcmp(filePath, "") == 0 && strcmp(arbitraryCodeExecute, "") == 0){
        repl(filePath);
        return 0;
    }

    if (checkIfValidFileEnd(filePath) == 0 && strcmp(arbitraryCodeExecute, "") == 0){
        raiseErrorMacro(createPosition(0, 0, 1, filePath, ""), "File does not end with one of valid file extensions");
    }

    if (filePath != NULL && strlen(filePath) > 0 && strcmp(arbitraryCodeExecute, "") == 0){
        ENTRY_POINT_FILE = getvalueByIndex(fileArgIndex);
        char *dir_copy = strdup(ENTRY_POINT_FILE);
        chdir(dirname(dir_copy));
        free(dir_copy);

        char *base_copy = strdup(ENTRY_POINT_FILE);
        char *realName = basename(base_copy);

        fileReadReturn mainFile = readFile(realName);
        if (mainFile.exists == 0){
            Position pos = (Position){.line = 0, .start = 0, .end = 0, .file = ""};
            raiseErrorMacro(pos, "File not found.");
        }

        char code[mainFile.size + 3];
        strcpy(code, mainFile.content);
        strcat(code, "\n>>");

        initLowLevelFuncs();
        dynamicToken toks = {0,0,0};
        entryPointParser(buildAst(lex(code, realName, toks, 1, "", 0)));
        free(base_copy);
        free(mainFile.content);
    }
    else if (strcmp(arbitraryCodeExecute, "") != 0){
        initLowLevelFuncs();
        dynamicToken toks = {0,0,0};
        entryPointParser(buildAst(lex(arbitraryCodeExecute, "CLI.dio", toks, 1, "", 0)));
    }
    
    return 0;
}