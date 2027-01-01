#ifndef APPINFO__H
#define APPINFO__H

#include <stdio.h>
#include <sys/time.h>

typedef struct {
    struct timeval startTime;
    struct timeval endTime;
    int wasSetEnd;
} timestamp;

typedef struct appInfo{
    char* version;
    char* platform;
    char* appName;
    char* buildType;
    timestamp lexer;
    timestamp ast;
    timestamp parser;
}appInfo;

void initAppInfo();
void getAppInfoOut();
appInfo getAppInfo();
void endLexerTime();
void endAstTime();
void endParserTime();
void printOutTimes();

#endif