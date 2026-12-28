char* getSTD(){
    return "\
#pragma once\n\
\n\
#namespace STD\n\
\n\
def SUMOUT(int : a, int : b)\n\
    STD->out(a + b)\n\
end\n\n\
";
}