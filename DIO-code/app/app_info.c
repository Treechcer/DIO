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
    int c = 0;
    int sum = 0;
    if (app.lexer.wasSetEnd){
        int cal = calculateMS(app.lexer);
        printf("Lexer took: %ims\n", cal);
        sum += cal;
        c++;
    }
    if (app.ast.wasSetEnd){
        int cal = calculateMS(app.ast);
        printf("Ast took: %ims\n", cal);
        sum += cal;
        c++;
    }
    if (app.parser.wasSetEnd){
        int cal = calculateMS(app.parser);
        printf("Paser took: %ims\n", cal);
        sum += cal;
        c++;
    }
    double avg = sum / (double) c;

    if (avg > 0){
        printf("Average modul time: %.1fms\n", avg);
    }
    
    printf("Total modul time: %ims\n", sum);
}

appInfo getAppInfo(){
    return app;
}

void getAppInfoOut(){
    printf("---------------------------\n");
    printf("Software: '%s' ver.: %s\nplatform: %s\nbuild type: %s\n", app.appName, app.version, app.platform, app.buildType);
    printf("---------------------------\n");
}