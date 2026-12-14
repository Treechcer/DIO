#include <stdio.h>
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
#include "../libraries/helper_functions.h"
#include "../libraries/errors.h"

//I want to make "smart linter", meaning I have to executer lexer and AST, meaning I have to get file input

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

    dynamicToken toks = {0,0,0};
    toks = lex(mainFile.content, fileName, toks, 0, "");
}