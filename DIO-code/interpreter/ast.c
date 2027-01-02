#include<stdio.h>
#include<string.h>

#include"../libraries/dynamic_array.h"
#include"./ast.h"
#include"../libraries/helper_functions.h"
#include"../libraries/data/macros.h"
#include"./token.h"
#include"../libraries/errors.h"
#include"./lexer.h"
#include "../app/app_info.h"

int g_index = 0;

//FUNCTION PREDEF

Node* parseExpression(dynamicToken* toks);
Node* parseGenericNode(dynamicToken* toks);
Node* parseArrayAcessNode(dynamicToken* toks);
Node* parseFunctionCall(dynamicToken* toks);
Node* parseStringGeneral(dynamicToken* toks);
Node* createNumArray(dynamicToken* toks, Position pos);
Node* parseEnumAccess(dynamicToken* toks);
Node* parseStrcutAcess(dynamicToken* toks);
Node* parseFunctionCreate(dynamicToken* toks);

//Node* parseExpression(dynamicToken toks);

Node* createNode(){
    Node* node = malloc(sizeof(Node));
    node->arbitraryData.isNegation = 0;
    return node;
}

Token checkCurrenToken(dynamicToken* toks){
    if (g_index  < toks->count){
        return toks->items[g_index];
    }
    return (Token){0};
}

Token shiftToken(dynamicToken* toks){
    if (g_index+1 < toks->count){
        g_index++;
        //printf("%i : %s\n", toks->items[g_index-1].identifier, toks->items[g_index-1].value);
        return toks->items[g_index-1];
    }
    return (Token){0};
}

Token checkTokenAt(dynamicToken* toks, int offset){
    int index = g_index + offset;
    if (index >= 0 && index < toks->count){
        return toks->items[index];
    }
    return (Token){0};
}

Node* parseFactor(dynamicToken* toks){
    Node* pNode = parseEnumAccess(toks);
    if (pNode == NULL){
        pNode = parseStrcutAcess(toks);
    }

    if (pNode != NULL){
        return pNode;
    }

    Token tok = checkCurrenToken(toks);

    if (tok.identifier == MINUS){
        Token minus = shiftToken(toks);
        Token num2 = shiftToken(toks);

        Node* node = createNode();
        node->type = NUMBERNODE;
        node->data.numberNode = malloc(sizeof(numberNode));
        node->data.numberNode->value = convertToDouble(num2.value) * (-1);
        node->pos = copyPos(&tok.pos);

        return node;
    }

    if (strcmp("maybe", tok.value) == 0) {
        Token tok = shiftToken(toks);
        Node* retNode = createNode();
        retNode->type = MAYBENODE;
        retNode->data.maybeNode = malloc(sizeof(maybeNode));
        retNode->pos = copyPos(&tok.pos);
        return retNode;
    }

    if (tok.identifier == INT || tok.identifier == FLOAT){
        Token tok = shiftToken(toks);
        Node* node = createNode();
        node->type = NUMBERNODE;
        node->data.numberNode = malloc(sizeof(numberNode));
        node->data.numberNode->value = convertToDouble(tok.value);
        node->arbitraryData.isNegation = checkTokenAt(toks, -2).identifier == NOTOPERATOR;
        node->pos = copyPos(&tok.pos);

        return node;
    }

    if (tok.identifier == IDENTIFIER){
        shiftToken(toks);
        Node* node = createNode();
        node->type = VARIABLENODE;
        node->data.variableNode = malloc(sizeof(variableNode));
        node->data.variableNode->name = tok.value;
        node->data.variableNode->type = INTVAR;
        node->data.variableNode->value = NULL;
        node->pos = copyPos(&tok.pos);
        node->data.variableNode->arrayAcessIndex = NULL;
        node->data.variableNode->dataFlags.isFuncCall = 0;
        if (checkCurrenToken(toks).identifier == LSQUAREPAREN){
            //Null = no acess
            node->data.variableNode->arrayAcessIndex = parseArrayAcessNode(toks);
        }

        return node;
    }

    if (tok.identifier == LPAREN){
        shiftToken(toks);
        Node* node = parseExpression(toks);
        if (checkCurrenToken(toks).identifier != RPAREN){
            raiseErrorMacro(checkCurrenToken(toks).pos, "Right parentheses is missing.")
        }
        shiftToken(toks);
        return node;
    }

    return NULL;
}

Node* parseTerm(dynamicToken* toks){
    int not = 0;
    if (checkCurrenToken(toks).identifier == NOTOPERATOR){
        not = 1;
        shiftToken(toks);
    }
    
    Node* left = parseFactor(toks);
    if (left == NULL) return NULL;
    if (left->arbitraryData.isNegation == 0){
        left->arbitraryData.isNegation = not;
    }

    while (checkCurrenToken(toks).identifier == MUL || checkCurrenToken(toks).identifier == DIV || checkCurrenToken(toks).identifier == OROPERATOR || checkCurrenToken(toks).identifier == ANDOPERATOR) {
        Token tokOp = shiftToken(toks);
        Node* right = parseFactor(toks);

        Node* pNode = createNode();
        pNode->type = BINOPNODE;
        pNode->data.binOpNode = malloc(sizeof(binOpNode));
        pNode->data.binOpNode->left = left;
        pNode->data.binOpNode->op = tokOp.identifier;
        pNode->data.binOpNode->right = right;
        
        Position* p = malloc(sizeof(Position));
        p->start = left->pos->start;
        p->end = right->pos->end;
        p->line = right->pos->line;
        p->end = right->pos->end;
    
        pNode->pos = p;

        left = pNode;
    }

    return left;
}

Node* parseNumberNodeAsArray(dynamicToken* toks){
    Token tok = checkCurrenToken(toks);
    char* val = tok.value;
    char* endptr;
    int num = strtol(val, &endptr, 10);
    
    if (!(val == endptr && *endptr != '\0')){
        Node* pNode = createNode();
        pNode->type = NUMBERARRAY;
        pNode->data.numberArrayNode = malloc(sizeof(numberArrayNode));
        pNode->data.numberArrayNode->value = malloc(sizeof(double));
        
        pNode->data.numberArrayNode->value[0] = num;
        pNode->data.numberArrayNode->length = 1;
        pNode->pos = &tok.pos;

        shiftToken(toks);

        return pNode;
    }

    return NULL;
}

Node* parseExpression(dynamicToken* toks){
    if (checkCurrenToken(toks).identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == EQUALS){
        Token nameTok = shiftToken(toks);
        shiftToken(toks);

        Node* value = parseExpression(toks);
        if (value == NULL) {
            return NULL;
        }

        Node* pNode = createNode();
        pNode->type = VARIABLENODE;
        pNode->data.variableNode = malloc(sizeof(variableNode));
        pNode->data.variableNode->name = nameTok.value;
        pNode->data.variableNode->type = INTVAR;
        pNode->data.variableNode->value = value;
        pNode->data.variableNode->arrayAcessIndex = NULL;
        pNode->pos = copyPos(value->pos);
        pNode->pos->start = nameTok.pos.start;
        pNode->data.variableNode->dataFlags.isFuncCall = 0;

        return pNode;
    }
    else if (checkCurrenToken(toks).identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == LSQUAREPAREN){
        Token nameTok = shiftToken(toks);
        Node* index = parseArrayAcessNode(toks);
        if (index == NULL) {
            raiseErrorMacro(checkCurrenToken(toks).pos, "NULL array acees");
        }

        if (checkCurrenToken(toks).identifier != EQUALS) {
            Node* retNode = createNode();
            retNode->type = VARIABLENODE;
            retNode->data.variableNode = malloc(sizeof(variableNode));
            retNode->data.variableNode->name = nameTok.value;
            retNode->data.variableNode->type = INTVAR;
            retNode->data.variableNode->value = NULL;
            retNode->data.variableNode->initialise = 0;
            retNode->data.variableNode->lastIndex = checkTokenAt(toks, -2).value;
            retNode->data.variableNode->arrayAcessIndex = index;
            retNode->pos = copyPos(&nameTok.pos);
            retNode->pos->end = index->pos->end;
            retNode->data.variableNode->dataFlags.isFuncCall = 0;
            return retNode;
        }
        
        Token t = shiftToken(toks);

        Node* value = parseStringGeneral(toks);
        variableTypes varType = STRINGVAR;

        if (value == NULL) {
            value = createNumArray(toks, checkCurrenToken(toks).pos);
            varType = NUMBERARRAY;
        }
        if (value == NULL){
            value = parseNumberNodeAsArray(toks);
            varType = NUMBERARRAY;
        }
        if (value == NULL){
            raiseErrorMacro(t.pos, "Not added support for this operation yet.")
        }

        Node* pNode = createNode();
        pNode->type = VARIABLENODE;
        pNode->data.variableNode = malloc(sizeof(variableNode));
        pNode->data.variableNode->name = nameTok.value;
        pNode->data.variableNode->type = varType;
        pNode->data.variableNode->value = value;
        pNode->data.variableNode->arrayAcessIndex = index;
        pNode->data.variableNode->initialise = 1;
        pNode->pos = copyPos(value->pos);
        pNode->pos->start = nameTok.pos.start;
        pNode->data.variableNode->dataFlags.isFuncCall = 0;

        return pNode;
    }

    Node* left = parseTerm(toks);

    while (checkCurrenToken(toks).identifier == PLUS || checkCurrenToken(toks).identifier == MINUS || checkCurrenToken(toks).identifier == LESSOREQAUL || checkCurrenToken(toks).identifier == LESSTHAN || checkCurrenToken(toks).identifier == MOREOREQUAL || checkCurrenToken(toks).identifier == MORETHAN || checkCurrenToken(toks).identifier == LEFTRIGHTEQUAL || checkCurrenToken(toks).identifier == NOTEQUAL) {
        Token tokOp = shiftToken(toks);
        Node* right = parseTerm(toks);

        Node* pNode = createNode();
        pNode->type = BINOPNODE;
        pNode->data.binOpNode = malloc(sizeof(binOpNode));
        pNode->data.binOpNode->left = left;
        pNode->data.binOpNode->op = tokOp.identifier;
        pNode->data.binOpNode->right = right;
        
        Position* p = malloc(sizeof(Position));
        p->start = left->pos->start;
        p->end = right->pos->end;
        p->line = right->pos->line;
        p->end = right->pos->end;

        pNode->pos = p;
        left = pNode;
    }

    return left;
}

/*
Position pos => starting pos, that may or may not have an end (it'll be overwritten)
*/
Node* createNumArray(dynamicToken* toks, Position pos){
    if (checkCurrenToken(toks).identifier != LSQUIGLYPAREN){
        return NULL;
    }
    shiftToken(toks); // {

    int arrSize = 0;
    double* values = malloc(arrSize * sizeof(double));

    while(checkCurrenToken(toks).identifier != RSQUIGLYPAREN){
        arrSize++;
        values = realloc(values, arrSize * sizeof(double));
        values[arrSize - 1] = atof(shiftToken(toks).value);
        if (checkCurrenToken(toks).identifier == COMMA){
            shiftToken(toks);
        }
    }

    pos.end = checkCurrenToken(toks).pos.end;

    if (checkCurrenToken(toks).identifier == RSQUIGLYPAREN){
        shiftToken(toks);
    }

    Node* ret = createNode();
    ret->pos = copyPos(&pos);
    ret->type = NUMBERARRAYNODE;
    ret->data.numberArrayNode = malloc(sizeof(numberArrayNode));
    ret->data.numberArrayNode->value = values;
    ret->data.numberArrayNode->length = arrSize;
    //ret->data.numberArrayNode->acessIndex = parseArrayAcessNode(toks); 

    return ret;
}

variableTypes charToGeneralType(char* text){
    if (strcmp(text, "int") == 0){
        return INTVAR;
    }
    else if (strcmp(text, "float") == 0){
        return FLOATVAR;
    }
    else if (strcmp(text, "bool") == 0){
        return BOOLVAR;
    }
    else if (strcmp(text, "string") == 0){
        return STRINGVAR;
    }

    return UNKNOWNVARTYPE;

}

Node* parseNewVariable(dynamicToken* toks){
    //Node* pNode = createNode();

    char* tv = checkCurrenToken(toks).value;
    TokenType tokT = UNKNOWNVARTYPE;
    int initialise = 0;
    int createNodeBool = 0;
    int isBool = 0;
    char* name;
    Node* value;

    if (checkCurrenToken(toks).identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == EQUALS){
        if ((checkTokenAt(toks, 2).identifier == IDENTIFIER && checkTokenAt(toks, 3).identifier == LPAREN) || (checkTokenAt(toks, 2).identifier == IDENTIFIER && checkTokenAt(toks, 3).identifier == ARROWACCESSOR && checkTokenAt(toks, 4).identifier == IDENTIFIER && checkTokenAt(toks, 5).identifier == LPAREN)){
            name = checkCurrenToken(toks).value;
            Position pos = shiftToken(toks).pos; // skips name
            shiftToken(toks); // skips =
            
            Node* retNode = createNode();
            retNode->pos = copyPos(&pos);
            retNode->type = VARIABLENODE;
            retNode->data.variableNode = malloc(sizeof(variableNode));
            retNode->data.variableNode->name = name;
            retNode->data.variableNode->type = UNKNOWNVARTYPE;
            retNode->data.variableNode->value = parseFunctionCall(toks);
            retNode->data.variableNode->initialise = 0;
            retNode->data.variableNode->dataFlags.isFuncCall = 1;
            retNode->data.variableNode->arrayAcessIndex = NULL;

            return retNode;
        }

        createNodeBool = 1;
        name = checkCurrenToken(toks).value;
        Position pos = shiftToken(toks).pos; // skips name
        shiftToken(toks); // skips =

        tokT = UNKNOWNVARTYPE;
    }
    else if (checkTokenAt(toks, 1).identifier == IDENTIFIER && checkTokenAt(toks, 2).identifier == EQUALS && ((checkTokenAt(toks, 3).identifier == IDENTIFIER && checkTokenAt(toks, 4).identifier == LPAREN) || (checkTokenAt(toks, 3).identifier == IDENTIFIER && checkTokenAt(toks, 4).identifier == ARROWACCESSOR && checkTokenAt(toks, 5).identifier == IDENTIFIER && checkTokenAt(toks, 6).identifier == LPAREN))) {
        //function is found
        createNodeBool = 1;
        Token expectedType = shiftToken(toks);
        name = shiftToken(toks).value;
        shiftToken(toks); // skips =

        Node* retNode = createNode();
        retNode->pos = copyPos(&expectedType.pos);
        retNode->type = VARIABLENODE;
        retNode->data.variableNode = malloc(sizeof(variableNode));
        retNode->data.variableNode->name = name;
        retNode->data.variableNode->type = charToGeneralType(expectedType.value);
        retNode->data.variableNode->value = parseFunctionCall(toks);
        retNode->data.variableNode->initialise = 1;
        retNode->data.variableNode->dataFlags.isFuncCall = 1;
        retNode->data.variableNode->arrayAcessIndex = NULL;

        return retNode;
    }
    else if (checkCurrenToken(toks).identifier == KEYWORD && (strcmp(tv, "int") == 0 || strcmp(tv, "float") == 0 || strcmp(tv, "bool") == 0)){
        if (checkTokenAt(toks, 3).identifier != LSQUIGLYPAREN){
            createNodeBool = 1;
            Position pos = shiftToken(toks).pos; // skips int | float ........
            name = checkCurrenToken(toks).value;
            shiftToken(toks); // skips name
            shiftToken(toks); // skips =

            if (strcmp(tv, "int") == 0){
                tokT = INTVAR;
            }
            else if (strcmp(tv, "float") == 0) {
                tokT = FLOATVAR;
            }
            else if (strcmp(tv, "bool") == 0){
                tokT = INTVAR;
                isBool = 1;
            }
            initialise = 1;
        }
        else {
            createNodeBool = 1;
            Position pos = shiftToken(toks).pos; // skips int (or float even?)
            name = checkCurrenToken(toks).value;
            shiftToken(toks); // skips name
            shiftToken(toks); // skips =
            //shiftToken(toks); // {
            
            Node* ret = createNumArray(toks, pos);

            Node* retNode = createNode();
            retNode->pos = copyPos(&pos);
            retNode->type = VARIABLENODE;
            retNode->data.variableNode = malloc(sizeof(variableNode));
            retNode->data.variableNode->type = NUMBERARRAY;
            retNode->data.variableNode->value = ret; 
            retNode->data.variableNode->initialise = 1;
            retNode->data.variableNode->name = name;
            retNode->data.variableNode->arrayAcessIndex = NULL;
            retNode->data.variableNode->dataFlags.isFuncCall = 0;

            return retNode;
        }
        
    }
    else if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(tv, "string") == 0){
        createNodeBool = 1;
        Position pos = shiftToken(toks).pos; // string
        name = checkCurrenToken(toks).value;
        shiftToken(toks); // skips name
        shiftToken(toks); // skips =
        
        tokT = STRINGVAR;
        shiftToken(toks); // '

        char* val;
        int len = 0;
        int pos_ = g_index;

        while (toks->items[pos_].identifier != QUOTE){
            len += strlen(toks->items[pos_].value);
            pos_++;
        }
        char* value = "";
        if (len > 0){
            char* buffer = malloc(len);
            
            //printf("%s %i\n", checkCurrenToken(toks).value, len);

            strcpy(buffer, checkCurrenToken(toks).value);
            shiftToken(toks);
            while(checkCurrenToken(toks).identifier != QUOTE){
                strcat(buffer, checkCurrenToken(toks).value);
                shiftToken(toks);
            }

            value = buffer;
            //printf("'%s'", buffer);
        }
        //printf("%s\n", value);
        
        //printf("%s", checkCurrenToken(toks).value);
        pos.end = shiftToken(toks).pos.end; //'

        initialise = 1;

        Node* strNode = createNode();
        strNode->type = STRINGNODE;
        strNode->data.stringNode = malloc(sizeof(stringNode));
        strNode->data.stringNode->value = value;
        strNode->data.stringNode->length = len;
        //printf("%s : %s\n", value, strNode->data.stringNode->value);

        Node* retNode = createNode();
        retNode->pos = copyPos(&pos);
        retNode->type = VARIABLENODE;
        retNode->data.variableNode = malloc(sizeof(variableNode));
        retNode->data.variableNode->name = name;
        retNode->data.variableNode->type = tokT;
        retNode->data.variableNode->value = strNode; 
        retNode->data.variableNode->initialise = initialise;
        retNode->data.variableNode->arrayAcessIndex = NULL;
        retNode->data.variableNode->dataFlags.isFuncCall = 0;

        return retNode;
    }
    else if (checkCurrenToken(toks).identifier == ATSIGN){
        shiftToken(toks); //@

        Node* retNode = createNode();
        Token t = checkCurrenToken(toks);
        retNode->pos = copyPos(&t.pos);
        retNode->type = VARIABLENODE;
        retNode->data.variableNode = malloc(sizeof(variableNode));
        retNode->data.variableNode->dataFlags.structType = checkCurrenToken(toks).value;
        retNode->data.variableNode->dataFlags.isFuncCall = 0;

        shiftToken(toks); //struct name

        retNode->data.variableNode->name = checkCurrenToken(toks).value;
        retNode->data.variableNode->initialise = 1;
        retNode->data.variableNode->arrayAcessIndex = NULL;
        retNode->data.variableNode->value = NULL;
        retNode->data.variableNode->type = STRUCTTYPE;

        shiftToken(toks); //name

        return retNode;
    }
    else if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(checkCurrenToken(toks).value, "func") == 0){
        Token tok = checkCurrenToken(toks);
        
        Node* retNode = createNode();
        retNode->pos = copyPos(&tok.pos);
        retNode->type = VARIABLENODE;
        retNode->data.variableNode = malloc(sizeof(variableNode));
        retNode->data.variableNode->type = VAR_FUNCTION;
        retNode->data.variableNode->value = parseFunctionCreate(toks);

        if (retNode->data.variableNode->value == NULL){
            raiseErrorMacro(tok.pos, "Value could not be parsed for function type var")
        }

        return retNode;
    }

    if (createNodeBool){
        value = parseExpression(toks);
        if (value == NULL && strcmp(checkCurrenToken(toks).value, "maybe") == 0){
            printf("Can this ever run?");
        }
        if (value == NULL) {
            return NULL; 
        }

        Node* retNode = createNode();
        retNode->pos = copyPos(value->pos);
        retNode->type = VARIABLENODE;
        retNode->data.variableNode = malloc(sizeof(variableNode));
        retNode->data.variableNode->name = name;
        retNode->data.variableNode->type = tokT;
        retNode->data.variableNode->value = value;
        retNode->data.variableNode->initialise = initialise;
        retNode->data.variableNode->arrayAcessIndex = NULL;
        retNode->data.variableNode->dataFlags.isFuncCall = 0;

        //printf("%s\n", name);
        //printf("%i\n", tokT);
        //printf("%s\n", value);
        //printf("%i\n", initialise);

        if (isBool){
            //printf("%f\n", retNode->data.variableNode->value->data.numberNode->value);
            if (retNode->data.variableNode->value->data.numberNode->value > 1){
                retNode->data.variableNode->value->data.numberNode->value = 1;
            }
            else if (retNode->data.variableNode->value->data.numberNode->value < 0) {
                retNode->data.variableNode->value->data.numberNode->value = 0;
            }
        }

        return retNode;
    }

    return NULL;
}

Node* parseGoto(dynamicToken* toks){
    if (toks->items[g_index].identifier == KEYWORD && strcmp(toks->items[g_index].value, "goto") == 0){
        Node* pNode = createNode();
        pNode->pos = copyPos(&toks->items[g_index].pos);
        pNode->type = GOTONODE;
        pNode->data.gotoNode = malloc(sizeof(gotoNode));
        shiftToken(toks);
        if (checkCurrenToken(toks).identifier == LPAREN){
            pNode->data.gotoNode->binOpNode = parseExpression(toks);
        }
        else{
            dynamicToken dt = {0,0,0};
            Token tok = (Token){.value = "1 + 0", .identifier = INT};
            DYN_PUSH(tok, dt);
            pNode->data.gotoNode->binOpNode = parseExpression(toks);
        }
        pNode->data.gotoNode->name = shiftToken(toks).value;
        //printf("%s", pNode->data.gotoNode->name);

        return pNode;
    }
    else if (toks->items[g_index].identifier == GOTONAME) {
        Node* pNode = createNode();
        pNode->pos = copyPos(&toks->items[g_index].pos);
        pNode->type = GOTOIDENTIFIER;
        pNode->data.gotoIdefier = malloc(sizeof(gotoIdefier));
        pNode->data.gotoIdefier->name = shiftToken(toks).value;

        return pNode;
    }

    return NULL;
}

Node* parseCodeBlock(dynamicToken* toks, nodeType nt){
    //Should this also have start / end? Line can't be same here!
    Node* pNode = createNode();
    pNode->type = CODEBLOCK;
    pNode->data.codeBlock = malloc(sizeof(codeBlock));
    
    pNode->data.codeBlock->nodes.count = 0;
    pNode->data.codeBlock->nodes.size = 0;
    pNode->data.codeBlock->nodes.items = NULL;

    while (g_index < (toks->count)-1) {
        Token tok = checkCurrenToken(toks);
        if (tok.identifier == KEYWORD && (strcmp(tok.value, "end") == 0 || (nt == CONDITION && (strcmp(tok.value, "elseif") == 0 || strcmp(tok.value, "else") == 0)))){
            break;
        }

        if (tok.identifier == END){
            shiftToken(toks);
            continue;
        }

        Node* node = parseGenericNode(toks);

        DYN_PUSH(node, pNode->data.codeBlock->nodes);
    }
    return pNode;
}

Node* parseCondition(dynamicToken* toks){
    Token tok = checkCurrenToken(toks);

    int if_ = strcmp(tok.value, "if") == 0;
    int elseif_ = strcmp(tok.value, "elseif") == 0;
    int else_ = strcmp(tok.value, "else") == 0;

    if (tok.identifier == KEYWORD && (if_ || elseif_ || else_)){
        Token t = shiftToken(toks);
        if (strcmp(checkCurrenToken(toks).value, "(") != 0 && strcmp(tok.value, "else") != 0){
            raiseErrorMacro(checkCurrenToken(toks).pos, "Condition or else is missing.");
        }

        Node* pNode = createNode();

        pNode->pos = copyPos(&t.pos);
        pNode->pos->end = checkCurrenToken(toks).pos.end;

        pNode->type = CONDITION;
        pNode->data.condition = malloc(sizeof(condition));

        //pNode->data.condition->codeBlock = malloc(sizeof(codeBlock));
        pNode->data.condition->alternative = NULL;

        if (else_) {
            pNode->data.condition->binOpNode = createNode();
            pNode->data.condition->binOpNode->type = NUMBERNODE;
            pNode->data.condition->binOpNode->data.numberNode = malloc(sizeof(numberNode));
            pNode->data.condition->binOpNode->data.numberNode->value = 1;
        }
        else {
            pNode->data.condition->binOpNode = parseExpression(toks);
        }

        pNode->data.condition->codeBlock = parseCodeBlock(toks, CONDITION);

        if (if_){
            pNode->data.condition->conditionType = IFCONDITION;
        }
        else if (elseif_) {
            pNode->data.condition->conditionType = ELSEIFCONDITION;
        }
        else{
            pNode->data.condition->conditionType = ELSECONDITION;
        }

        while (checkCurrenToken(toks).identifier == KEYWORD && (strcmp(checkCurrenToken(toks).value, "elseif") == 0 || strcmp(checkCurrenToken(toks).value, "else") == 0)) {
            Node* branch = parseCondition(toks);
            pNode->data.condition->alternative = branch;
            break;
        }

        if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(checkCurrenToken(toks).value, "end") == 0) {
            shiftToken(toks);
        }

        return pNode;
    }

    return NULL;
}

dynamicNode createFunctionParams(dynamicToken* toks){
    //does this need handled position? I think it doesn't no?
    dynamicNode nodes = {0,0,0};

    if (checkCurrenToken(toks).identifier == LPAREN){
        shiftToken(toks);
    }

    while (checkCurrenToken(toks).identifier != RPAREN){
        Node* n = parseGenericNode(toks);

        if (n == NULL){
            raiseErrorMacro(checkCurrenToken(toks).pos, "Could't create node for this specific token.");
        }

        if (n->type == VARIABLENODE && checkCurrenToken(toks).identifier == LSQUAREPAREN){
            shiftToken(toks); // [
            n->data.variableNode->lastIndex = checkCurrenToken(toks).value;
            shiftToken(toks); // num
            shiftToken(toks); // ]
        }
        else{
            //n->data.variableNode->lastIndex = "-1";
        }

        DYN_PUSH(n, nodes);
        
        if (checkCurrenToken(toks).identifier == COMMA){
            shiftToken(toks);
        }
        else if (checkCurrenToken(toks).identifier != RPAREN){
            raiseErrorMacro(checkCurrenToken(toks).pos, "The right parentheses is missing");
        }
    }

    if (checkCurrenToken(toks).identifier == RPAREN){
        shiftToken(toks);
    }

    return nodes;
}

Node* parseFunctionCreate(dynamicToken* toks){
    Token tok = checkCurrenToken(toks);

    int isNormalDef = tok.identifier == KEYWORD && strcmp(tok.value, "def") == 0;
    int isVarDef = tok.identifier == KEYWORD && strcmp(tok.value, "func") == 0;

    if (isNormalDef == 1 || isVarDef == 1){
        Node* pNode = createNode();
        pNode->type = FUNCTION;
        pNode->data.function = malloc(sizeof(function));
        pNode->data.function->inputs = (dynamicNode){0,0,0};
        pNode->data.function->returnType = UNKNOWNVARTYPE; //no return, if this will be set to something else there is return!
        
        Token tempT = checkCurrenToken(toks);
        pNode->pos = copyPos(&tempT.pos);

        shiftToken(toks); //def / func
        int publicity = 1; // 1 public, 0 private

        Token pubTok = checkCurrenToken(toks);
        if (strcmp(pubTok.value, "public") == 0 || strcmp(pubTok.value, "private") == 0){
            publicity = (strcmp(pubTok.value, "public") == 0 || !(strcmp(pubTok.value, "private") == 0));
            shiftToken(toks);
        }
        if (isVarDef == 1){
            publicity = 1;
        }

        pNode->data.function->publicity = publicity;

        char* name = checkCurrenToken(toks).value;
        shiftToken(toks); //name
        shiftToken(toks); //(

        int c = 0;
        while (checkCurrenToken(toks).identifier != RPAREN){
            Token tokType = shiftToken(toks); // tokenType
            char* type = tokType.value; 
            if (shiftToken(toks).identifier != COLON){
                //printf("%s", checkCurrenToken(toks).value);
                raiseErrorMacro(checkCurrenToken(toks).pos, "Missing ':'");
            }
            Token t = shiftToken(toks);
            char* name = t.value;

            //in created fuction we HAVE to define variable, in call we can call prettymuch whatever...

            Node* dynNode = createNode();
            
            dynNode->pos = copyPos(&tokType.pos);
            dynNode->pos->end = t.pos.end;
            
            dynNode->type = VARIABLENODE;
            dynNode->data.variableNode = malloc(sizeof(variableNode));
            dynNode->data.variableNode->name = name;
            dynNode->data.variableNode->dataFlags.isFuncCall = 0;

            if (strcmp("int", type) == 0){
                dynNode->data.variableNode->type = INTVAR;
            }
            else if (strcmp("float", type) == 0) {
                dynNode->data.variableNode->type = FLOATVAR;
            }
            else if (strcmp("bool", type) == 0) {
                dynNode->data.variableNode->type = BOOLVAR;
            }
            else if (strcmp("any", type) == 0) {
                dynNode->data.variableNode->type = UNKNOWNVARTYPE;
            }
            else if (c == 0 && isVarDef == 1 && strcmp(type, "this") == 0){
                dynNode->data.variableNode->type = VAR_SELF;
            }
            else{
                //printf("%s", type);
                raiseErrorMacro(tokType.pos, "Incorrect type for variable");
            }

            //printf("%s. %s\n", name, type);
            DYN_PUSH(dynNode, pNode->data.function->inputs);
            if (checkCurrenToken(toks).identifier != RPAREN){
                shiftToken(toks);
            }
            
            c++;
        }
        shiftToken(toks);

        if (checkCurrenToken(toks).identifier == FUNCTIONRETURNTYPE){
            Token t = checkCurrenToken(toks);
            pNode->data.function->returnType = (strcmp("int", t.value) == 0) ? INTVAR : (strcmp("float", t.value) == 0) ? FLOATVAR : (strcmp("bool", t.value) == 0) ? BOOLVAR : (strcmp("string", t.value) == 0) ? STRINGVAR : UNKNOWNVARTYPE;
            
            if (pNode->data.function->returnType == UNKNOWNVARTYPE && (strcmp("void", t.value) != 0)){
                raiseErrorMacro(t.pos, "Function has non compatible type as return type");
            }
            shiftToken(toks);
        }

        //pNode = createFunctionParams(toks, pNode);
        pNode->data.function->name = name;
        pNode->data.function->namespace = checkCurrenToken(toks).pos.nameSpace;
        pNode->data.function->codeBlock = parseCodeBlock(toks, FUNCTION);
        if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(checkCurrenToken(toks).value, "end") == 0) {
            shiftToken(toks);
        }

        return pNode;
    }

    return NULL;
}

Node* parseFunctionCall(dynamicToken* toks){
    Token tok = checkCurrenToken(toks);

    int namespaceAccessor = 0;
    if (tok.identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == ARROWACCESSOR && checkTokenAt(toks, 3).identifier == LPAREN){
        namespaceAccessor = getNamespaceMap(tok.value);

        shiftToken(toks);
        shiftToken(toks);
        tok = checkCurrenToken(toks);
    }
    else {
        namespaceAccessor = tok.pos.nameSpace;
    }

    if (tok.identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == LPAREN){
        char* functionName = shiftToken(toks).value;
        Node* pNode = createNode();
        pNode->type = FUNCTIONCALL;
        pNode->data.functionCall = malloc(sizeof(functionCall));
        pNode->data.functionCall->name = functionName;
        pNode->pos = copyPos(&tok.pos);
        pNode->data.functionCall->inputs = createFunctionParams(toks);
        pNode->data.functionCall->nextCall = NULL;
        pNode->data.functionCall->namespace = namespaceAccessor;

        if (checkCurrenToken(toks).value != NULL && checkCurrenToken(toks).identifier == COLON){
            shiftToken(toks);
            pNode->data.functionCall->nextCall = parseFunctionCall(toks);

            if (pNode->data.functionCall->nextCall == NULL){
                raiseErrorMacro(*pNode->pos, "Something went wrong when parsing...");
            }
        }

        return pNode;
    }

    return NULL;
}

Node* parseLoop(dynamicToken* toks){
    Token t = checkCurrenToken(toks);
    //printf("%i ; %s\n", t.identifier, t.value);
    if (t.identifier == KEYWORD && strcmp(t.value, "while") == 0){
        Token start = shiftToken(toks); //while
        if (checkCurrenToken(toks).identifier != LPAREN){
            raiseErrorMacro(checkCurrenToken(toks).pos, "Unclosed bracket in loop");
        }
        shiftToken(toks); //(
        Node* binOp = parseExpression(toks);

        Token end = shiftToken(toks); //)

        Node* pNode = createNode();
        pNode->pos = copyPos(&start.pos);
        pNode->pos->end = end.pos.end;

        pNode->type = LOOPNODE;
        pNode->data.loopNode = malloc(sizeof(loopNode));
        pNode->data.loopNode->codeBlock = parseCodeBlock(toks, LOOPNODE);
        pNode->data.loopNode->binOpNode = binOp;
        pNode->data.loopNode->loopType = WHILE;

        if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(checkCurrenToken(toks).value, "end") == 0) {
            shiftToken(toks);
        }

        return pNode;
    }
    else if (t.identifier == KEYWORD && strcmp(t.value, "for") == 0){
        Token start = shiftToken(toks); //for
        if (checkCurrenToken(toks).identifier != LPAREN){
            raiseErrorMacro(checkCurrenToken(toks).pos, "Unclosed bracket in loop");
        }
        shiftToken(toks); //(
        Node* init = parseGenericNode(toks);
        shiftToken(toks);
        Node* binOp = parseExpression(toks);
        shiftToken(toks);
        Node* endStatement = parseGenericNode(toks);
        
        //printf("%i", init->type);
        //printf("%i", endStatement->type);
        
        Token end = shiftToken(toks); //)

        Node* pNode = createNode();
        pNode->pos = copyPos(&start.pos);
        pNode->pos->end = end.pos.end;
        
        pNode->type = LOOPNODE;
        pNode->data.loopNode = malloc(sizeof(loopNode));
        pNode->data.loopNode->codeBlock = parseCodeBlock(toks, LOOPNODE);
        pNode->data.loopNode->binOpNode = binOp;
        pNode->data.loopNode->init = init;
        pNode->data.loopNode->endStatement = endStatement;
        pNode->data.loopNode->loopType = FOR;

        if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(checkCurrenToken(toks).value, "end") == 0) {
            shiftToken(toks);
        }

        return pNode;
    }

    return NULL;
}

Node* parseStringGeneral(dynamicToken* toks){
    if (checkCurrenToken(toks).identifier == QUOTE){
        Token start = shiftToken(toks);
        //char* val;
        int len = 0;
        int pos = g_index;

        while (toks->items[pos].identifier != QUOTE){
            len += strlen(toks->items[pos].value);
            pos++;
        }
        char* value = NULL;
        if (len > 0){
            char* buffer = malloc(len + 1);
            
            strcpy(buffer, checkCurrenToken(toks).value);
            shiftToken(toks);
            while(checkCurrenToken(toks).identifier != QUOTE){
                strcat(buffer, checkCurrenToken(toks).value);
                shiftToken(toks);
            }

            value = buffer;
        }

        Token end = shiftToken(toks); //'

        Node* stringNode = malloc(sizeof(*stringNode));
        stringNode->pos = copyPos(&start.pos);
        stringNode->pos->end = end.pos.end;

        stringNode->type = STRINGNODE;
        stringNode->data.stringNode = malloc(sizeof(*stringNode));
        stringNode->data.stringNode->value = value;
        stringNode->data.stringNode->length = len;

        return stringNode;
    }

    return NULL;
}

Node* parseReturn(dynamicToken* toks){
    if (strcmp(checkCurrenToken(toks).value, "return") == 0 && checkCurrenToken(toks).identifier == KEYWORD){
        shiftToken(toks);
        Node* pNode = createNode();
        pNode->type = RETRUNNODE;
        pNode->data.nodeRetun = malloc(sizeof(returnNode));
        pNode->data.nodeRetun->binOpNode = parseGenericNode(toks);

        return pNode;
    }

    return NULL;
}

Node* parseArrayAcessNode(dynamicToken* toks){
    if (checkCurrenToken(toks).identifier != LSQUAREPAREN){
        return NULL;
    }

    shiftToken(toks);
    Node* indexNode = parseExpression(toks);
    if (indexNode == NULL) {
        raiseErrorMacro(checkCurrenToken(toks).pos, "Array access index is missing.");
    }
    if (checkCurrenToken(toks).identifier != RSQUAREPAREN) {
        raiseErrorMacro(checkCurrenToken(toks).pos, "Expected ']' after array access index.");
    }
    shiftToken(toks);

    return indexNode;
}

Node* parseEnum(dynamicToken* toks){

    if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(checkCurrenToken(toks).value, "typedef") == 0 && strcmp(checkTokenAt(toks, 1).value, "enum") == 0){
        Position pos = checkCurrenToken(toks).pos;
        shiftToken(toks); //typedef
        shiftToken(toks); //enum

        Node* pNode = createNode();
        pNode->pos = copyPos(&pos);
        pNode->type = ENUMCREATE;
        pNode->data.enumTypeNode = malloc(sizeof(enumTypeNode));
        pNode->data.enumTypeNode->enumName = shiftToken(toks).value; //name
        pNode->data.enumTypeNode->namespace = checkCurrenToken(toks).pos.nameSpace;
        pNode->data.enumTypeNode->enumValues = (dynamicNode){0,0,0};

        shiftToken(toks); //{
        shiftToken(toks);

        double nextVal = 0;

        while (checkCurrenToken(toks).identifier != RSQUIGLYPAREN){
            char* name = shiftToken(toks).value;
            if (checkCurrenToken(toks).identifier == EQUALS){
                shiftToken(toks);
                Token t = shiftToken(toks);
                nextVal = convertToDouble(t.value);
                //printf("%s", t.value);
            }

            Node* enumNode = createNode();
            enumNode->type = ENUMVALUE;
            Token tok = checkTokenAt(toks, -1);
            enumNode->pos = copyPos(&tok.pos);
            enumNode->data.enumValuesNode = malloc(sizeof(enumValuesNode));
            enumNode->data.enumValuesNode->name = name;
            enumNode->data.enumValuesNode->value = nextVal;
            //printf("%s : %f\n", name, nextVal);
            if (checkCurrenToken(toks).identifier == COMMA){
                shiftToken(toks);
            }
            while (checkCurrenToken(toks).identifier == END){
                shiftToken(toks);
            }

            DYN_PUSH(enumNode, pNode->data.enumTypeNode->enumValues);
            nextVal++;
        }
        shiftToken(toks); // }
        return pNode;
    }

    return NULL;
}

Node* parseEnumAccess(dynamicToken* toks){
    Token tok = checkCurrenToken(toks);

    int nameSpace = tok.pos.nameSpace;
    int mv = 0;
    if (tok.identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == ARROWACCESSOR && checkTokenAt(toks, 2).identifier == IDENTIFIER && checkTokenAt(toks, 3).identifier == ARROWACCESSOR){
        nameSpace = getNamespaceMap(tok.value);
        mv = 1;
    }

    if (tok.identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == ARROWACCESSOR && !(checkTokenAt(toks, 3).identifier == LPAREN)){
        Node* retNode = createNode();
        retNode->pos = copyPos(&tok.pos);
        if (mv){
            shiftToken(toks);
            shiftToken(toks);
            tok = checkCurrenToken(toks);
        }

        retNode->type = ENUMACESS;
        retNode->data.enumAccessNode = malloc(sizeof(enumAccessNode));
        retNode->data.enumAccessNode->namespace = nameSpace;
        retNode->data.enumAccessNode->enumName = tok.value;
        shiftToken(toks);
        shiftToken(toks);
        retNode->data.enumAccessNode->accessorName = checkCurrenToken(toks).value;
        shiftToken(toks);
        retNode->pos->end = checkCurrenToken(toks).pos.end;

        return retNode;
    }

    return NULL;
}

Node* parseStruct(dynamicToken* toks){
    if (checkCurrenToken(toks).identifier == KEYWORD && strcmp(checkCurrenToken(toks).value, "typedef") == 0 && strcmp(checkTokenAt(toks, 1).value, "struct") == 0){
        shiftToken(toks); //typedef
        shiftToken(toks); //struct
        Token t = checkCurrenToken(toks);

        Node* pNode = createNode();
        pNode->type = STRUCTCREATE;
        pNode->pos = copyPos(&t.pos);
        pNode->data.structTypeNode = malloc(sizeof(structTypeNode));

        pNode->data.structTypeNode->namespace = checkCurrenToken(toks).pos.nameSpace;
        pNode->data.structTypeNode->structName = checkCurrenToken(toks).value;
        pNode->data.structTypeNode->structAttribute = (dynamicNode){0,0,0};

        shiftToken(toks); //name
        shiftToken(toks); //{
        shiftToken(toks); //end

        while (checkCurrenToken(toks).identifier != RSQUIGLYPAREN){
            //printf("%s\n", checkCurrenToken(toks).value);
            //printf("%i\n", checkCurrenToken(toks).identifier);
            Node* atrNode = parseNewVariable(toks);
            DYN_PUSH(atrNode, pNode->data.structTypeNode->structAttribute);
            while (checkCurrenToken(toks).identifier == END) {
                shiftToken(toks);
            }
            
            if (checkCurrenToken(toks).identifier == COMMA){
                shiftToken(toks);
            }

            while (checkCurrenToken(toks).identifier == END) {
                shiftToken(toks);
            }
        }

        shiftToken(toks);

        return pNode;
    }

    return NULL;
}

Node* parseStrcutAcess(dynamicToken* toks){
    if (checkCurrenToken(toks).identifier == IDENTIFIER && checkTokenAt(toks, 1).identifier == COLON && checkTokenAt(toks, 2).identifier == IDENTIFIER){
        Node* pNode = createNode();
        pNode->type = STRUCTACCESS;
        Token tok = checkCurrenToken(toks);
        pNode->pos = copyPos(&tok.pos);
        pNode->data.structAccessNode = malloc(sizeof(structAccessNode));
        pNode->data.structAccessNode->variableName = checkCurrenToken(toks).value;
        
        shiftToken(toks); //name
        shiftToken(toks); // :

        int namespace = checkCurrenToken(toks).pos.nameSpace;
    
        if (checkTokenAt(toks, 1).identifier == ARROWACCESSOR){
            namespace = getNamespaceMap(checkCurrenToken(toks).value);
            shiftToken(toks); //namespace name
            shiftToken(toks); //->
        }

        pNode->data.structAccessNode->namespace = namespace;
        pNode->data.structAccessNode->structMemberName = checkCurrenToken(toks).value;

        shiftToken(toks); // memberName

        if (checkCurrenToken(toks).identifier == EQUALS){
            shiftToken(toks); // =
            Node* node = parseExpression(toks);
            if (node != NULL){
                pNode->data.structAccessNode->addValue.binaryOperator = node;
                pNode->data.structAccessNode->varType = BINOP;
            }
            else if (checkTokenAt(toks, 1).identifier == END){
                //Numeric value? Maybe?
                shiftToken(toks); // =
                pNode->data.structAccessNode->addValue.numericValue = convertToDouble(checkCurrenToken(toks).value);
                shiftToken(toks); //numeric value

                pNode->data.structAccessNode->varType = INTVAR;
            }
            else if (checkCurrenToken(toks).identifier == QUOTE){
                pNode->data.structAccessNode->varType = STRINGVAR;
                shiftToken(toks); // =
                shiftToken(toks); // "

                pNode->data.structAccessNode->addValue.stringvalue = checkCurrenToken(toks).value;
                
                shiftToken(toks); // str val
                shiftToken(toks); // "
            }
            else{
                Token tok = checkCurrenToken(toks);
                printf("%s\n", tok.value);
                raiseErrorMacro(tok.pos, "Not parsed value in struct asigned");
            }
        }
        else{
            pNode->data.structAccessNode->addValue.noValue = 1;
        }

        return pNode;
    }

    return NULL;
}

Node* parseProgram(dynamicToken* toks) {
    //printf("AST!\n");
    Node* pNode = createNode();
    pNode->type = PROGRAMNODE;
    pNode->data.programNode = malloc(sizeof(programNode));
    
    pNode->data.programNode->nodes.count = 0;
    pNode->data.programNode->nodes.size = 0;
    pNode->data.programNode->nodes.items = NULL;

    while (g_index < (toks->count)-1) {
        //printf("%i : %li\n", g_index, (toks->count)-1);
        //printf("%s : %li\n", toks->items[g_index].value, toks->items[g_index].identifier);
        if (checkCurrenToken(toks).identifier == END){
            shiftToken(toks);
            continue;
        }

        Node* node = parseGenericNode(toks);

        if (node->type != NULLNODE){
            DYN_PUSH(node, pNode->data.programNode->nodes);
        }
        else{
            free(node);
        }
    }
    return pNode;
}

Node* exitNodeParse(dynamicToken* toks){
    Token tok = checkCurrenToken(toks);

    if (tok.identifier == KEYWORD && strcmp(tok.value, "exit") == 0){
        shiftToken(toks);
        Node* retNode = createNode();
        retNode->type = EXITNODE;

        return retNode;
    }

    return NULL;
}

Node* loopChangeNodeParse(dynamicToken* toks){
    Token tok = checkCurrenToken(toks);

    if (tok.identifier == KEYWORD && strcmp(tok.value, "continue") == 0){
        shiftToken(toks);
        Node* retNode = createNode();
        retNode->type = CONTINUE;

        return retNode;
    }
    else if (tok.identifier == KEYWORD && strcmp(tok.value, "break") == 0){
        shiftToken(toks);
        Node* retNode = createNode();
        retNode->type = BREAK;

        return retNode;
    }

    return NULL;
}

Node* parseGenericNode(dynamicToken* toks){
    Node* node = parseFunctionCall(toks);
    
    if (node == NULL){
        node = parseStringGeneral(toks);
    }
    if (node == NULL){
        node = parseExpression(toks);
    }
    if (node == NULL){
        node = parseStrcutAcess(toks);
    }
    if (node == NULL){
        node = parseLoop(toks);
    }
    if (node == NULL){
        node = parseNewVariable(toks);
    }
    if (node == NULL){
        node = parseGoto(toks);
    }
    if (node == NULL){
        node = parseCondition(toks);
    }
    if (node == NULL){
        node = parseFunctionCreate(toks);
    }
    if (node == NULL){
        node = parseReturn(toks);
    }
    if (node == NULL){
        node = exitNodeParse(toks);
    }
    if (node == NULL){
        node = parseEnum(toks);
    }
    if (node == NULL){
        node = parseStruct(toks);
    }
    if (node == NULL){
        node = loopChangeNodeParse(toks);
    }
    if (node == NULL){
        //this should probably stay last?
        node = createNumArray(toks, checkCurrenToken(toks).pos);
    }
    if (node == NULL){
        int skipped = 0;

        while ((checkCurrenToken(toks).identifier == END) && (g_index+1 < toks->count)){
            shiftToken(toks);
            skipped = 1;
        }

        if (skipped == 1){
            node = parseGenericNode(toks);
            if (node != NULL){
                return node;
            }
        }

        if (!(g_index+1 < toks->count) && node == NULL){
            Node* n = createNode();
            n->type = NULLNODE;

            return n;
        }

        printf("ERR: %i : %li\n", g_index, (toks->count)-1);
        printf("ERR: %s (ID: %i) \n", checkCurrenToken(toks).value, checkCurrenToken(toks).identifier);

        raiseErrorMacro(checkCurrenToken(toks).pos, "Generic error");
    }
    
    //printf("Node Type: %i\n", node->type);

    return node;
}

Node* buildAst(dynamicToken toks){
    if (toks.count == 0){
        exit(0);
    }
    Node* nodes = parseProgram(&toks);
    DYN_ARR_FREE(toks);
    g_index = 0;
    endAstTime();
    return nodes;
}