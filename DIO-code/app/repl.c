#include <string.h>

#include "../interpreter/token.h"
#include "../libraries/dynamic_array.h"
#include "../libraries/helper_functions.h"
#include "../libraries/errors.h"
#include "../interpreter/lexer.h"
#include "../interpreter/parser.h"
#include "../STD-lib/STD.h"

void repl(char* filePath){
    //TODO: fix???
    //This BAREALY works, can ruin one command, like "for (int a = 0; a < 10; a = a + 1); out(a); end;", adn doesn't throw out errors 

    initLowLevelFuncs();
    while (1){
        int inputCount = 0;
        char buffer[4096];
        dynamicToken STD = (dynamicToken){0,0,0};
        //keep STD for REPL?
        lex(getSTD(), "STDlib.dio", STD, 0, "STD", 0);
        activeteLowLevelFuncs("STD");
        printf("DIO REPL>> ");

        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            int canSkip = 0;
            for (int i = 0; i < strlen(buffer); i++){
                if (buffer[i] == ' ' || buffer[i] == ';' || buffer[i] == '\0' || buffer[i] == '\n'){
                    canSkip = 1;
                }
                else{
                    canSkip = 0;
                    break;
                }
            }

            if (canSkip == 0){
                if (inputCount == 0){
                    entryPointParser(buildAst(lex(buffer, "REPL.dio", STD, 0, "", 0)));
                }
                else{
                    parse((buildAst(lex(buffer, "REPL.dio", STD, 0, "", 0))));
                }
            }

            inputCount++;
        }
        else {
            break;
        }
    }
}
