#include <stdio.h>

#include "./app_info.h"
#include "../libraries/data/macros.h"
#include <stdio.h>
#include <sys/time.h>

appInfo app = {.appName = "dio", .version = VERSION, .platform = "UNKNOWN", .buildType = BUILDTYPE};

void initAppInfo(){
    #if defined(_WIN32)
        app.platform = "WINDOWS";
    #elif defined(__linux__)
        app.platform = "LINUX";
    #elif defined(__APPLE__)
        app.platform = "APPLE";
    #elif defined(__FreeBSD__)
        app.platform = "FREEBSD";
    #elif defined(__ANDROID__)
        app.platform = "ANDROID";
    #elif defined(__EMSCRIPTEN__) || defined(__wasm__)
        app.platform = "WEB";
    #endif

    gettimeofday(&app.lexer.startTime, NULL);
    gettimeofday(&app.ast.startTime, NULL);
    gettimeofday(&app.parser.startTime, NULL);
}

void endLexerTime(){
    app.lexer.wasSetEnd = 1;
    gettimeofday(&app.lexer.endTime, NULL);
}

void endAstTime(){
    app.ast.wasSetEnd = 1;
    gettimeofday(&app.ast.endTime, NULL);
}

void endParserTime(){
    app.parser.wasSetEnd = 1;
    gettimeofday(&app.parser.endTime, NULL);
}

int calculateMS(timestamp ts){
    return (ts.endTime.tv_sec - ts.startTime.tv_sec) * 1000000 + ts.endTime.tv_usec - ts.startTime.tv_usec;
}

void printOutTimes(){
    if (app.lexer.wasSetEnd){
        printf("Lexer took: %ims\n", calculateMS(app.lexer));
    }
    if (app.ast.wasSetEnd){
        printf("Ast took: %ims\n", calculateMS(app.ast));
    }
    if (app.parser.wasSetEnd){
        printf("Paser took: %ims\n", calculateMS(app.parser));
    }
}

appInfo getAppInfo(){
    return app;
}

void getAppInfoOut(){
    printf("---------------------------\n");
    printf("Software: '%s' ver.: %s\nplatform: %s\nbuild type: %s\n", app.appName, app.version, app.platform, app.buildType);
    printf("---------------------------\n");
}