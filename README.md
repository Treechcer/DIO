<!-- rules: >
<!-- markdownlint-disable MD037-->
<!-- markdownlint-disable MD033 -->
# Dio (Programming language)

![Version](https://img.shields.io/badge/version-0.1.0-blue.svg)
![License](https://img.shields.io/badge/license-BSD_3-green?logo=open-source-initiative)
<img src="./scripts/data/logo.png" width=48px style="inline-block" alt="Logo of Dio">

[![OctoCounts](https://api.octocounts.com/badge/Treechcer/DIO/branch/development)](https://octocounts.com/github/Treechcer/DIO/tree/development)

<!-- markdownlint-enable MD033 -->

<!--Non-HTML images

![Version](https://img.shields.io/badge/version-0.1.0-blue.svg?style=flat-square)
![License](https://img.shields.io/badge/license-BSD_3-green?logo=open-source-initiative)
![Dio](./scripts/data/logo.png)
-->

Dio is small open-source scripting programming language made in C that's supposed to run on most modern computer systems.

> [!IMPORTANT]
> This repository is still actively being worked on. Any contributions and feedback is welcomed. If you want to contribute please read [CONTRIBUTING.md](CONTRIBUTING.md)

## Current OS compatibility

|OS|Status (tested)|Runs as should|notes|
|-|-|-|-|
|Windows|✅|Yes||
|Linux|✅|Yes||
|Android|✅|Yes|Termux needs to be used|
|FreeBSD|🟨|Compiled, more testing needed||
|iOS|🟨|Compiled, more testing needed|a-shell needs to be used (with clang), seems to have some issue with python test script but seems that it works|
|Mac (Intel)|🟨|Yes||
|Mac (Apple silicone)|🟨|Compiled, more testing needed||
|WebApp|🟨|Untested|can technically run through WASM (more novelty than actual release) - full support not promised|
|OpenBSD|🟨|Was compiled but test haven't ran correctly (13 passed, 16 failed)||
|NetBSD|❌|Was not tested in any way but is planned to be supported in either releases or as working on that platform if compiled||
|HaikuOS|❌|Was not tested in any way but is planned to be supported in either releases or as working on that platform if compiled||
|ReactOS|❌|Was not tested in any way but is planned to be supported in either releases or as working on that platform if compiled||

## Release Cycle

Release cycle ins't set in any way. Time between any versions can be as long (or as short) as needed for that version. Any code in main branch ('Development' branch) is not meant as stable code and can be unfinished and may not run correctly, **only stable code is in the release**. Version are in format: **Major.Minor.Patch**.

Current platforms in releases (current and future):

- Windows
- Linux
- MacOS (Intel CPU)
- Android
- iOS (Dio version 0.1.1+)
- FreeBSD
- WebApp (Dio version 0.1.1+)

> NOTE: although Apple Silicone **should** work, I can't reliably compile for it, I don't own any Apple silicone machine.

## Compiling and Running

### Web Release

Some version of Dio will be running through github pages on URL: <https://treechcer.github.io/DIO/>

> Note: After the release of 0.2.0 Web Release will have the newest stable version uploaded and should have only stable on it.
> Note 2: The github pages are hosted from the branch "web-app".

### Compiling

To compile it run in the root of this repository command:

```sh
python3 ./scripts/compile.py
```

This automatically runs the language with params from ./scripts/CompileRunParams.txt (which is usually examples/ex[num].dio).

> Note: more info in [Readme.md](./scripts/readme.md)

## Documentation

Dio is procedural, statically typed programming language with optional semicolon. Working directory is generated through "-file" input, if you input "-file example/ex2.dio", DIO uses ./examples/ as it's working directory.

> Note: semicolon (;) is only needed when you try to do more statements one line.

### Origins

The name `Dio` comes from ancient Greek philosopher [Diogenes of Sinope](https://en.wikipedia.org/wiki/Diogenes) and his [bowl story](https://medium.com/@ricosutioso/diogenes-the-beggar-philosopher-fdd71946f641). Essentially, Diogenes saw kid drinking water from river with his hands, so he threw away his bowl (one of two things he owned). It's called `Dio` because it's trying to be minimalistic language.

### File extensions

DIO supports three file extensions:

- .dio
- .diogenes
- .diogenesdesinope

Everything else should raise error.

### Launch Params

#### -f / --file

This parametre tells dio which file to use.

> If this parametre isn't technically needed, it'll open "REPL" mode.

#### -d / --debug

This is now only used for writing out some values for this software (like version etc.).

#### -e / --execute

This executes whatever you type as next param. This was added for WebApp support.

#### -v / --version

This outputs current platform and version, immediately stops execution with exit code 0.

#### -a / --appInfo

This is used to print out just info about the app (platform, version, source).

### Variable types

- [x] int - basic number type, it's internally used as float.
- [x] float - basic number type, can be used with +, -, *, /, <, >, <=, >=, ==, !=.
- [x] string - basic text (can only be used as output and be concatenated with "+").
- [x] bool - integer that's ONLY checked while creating if has bool values, after initialization it can have ANY int/float value.
- [x] number arrays - part of int.

"any" could be seen as a variable type, but that is only used in function inputs.

### Comments

#### Single-line comments

Dio uses `>>` as the symbols for single-line comments. Comments end when lexer either find end of the line or the file ends.

#### Multi-line comments

Dio uses construction of `>*` (start) and `*<` (end) as multi-line comment, or the so called 'cat symbol' (**>* *<**). These comments end either when the file ends or when it finds the end symbol.

> Note: if you only ues `>*` everything afterwards will be taken af part of the comment.

### Variables

```py
>>Initialize 
int a = 10;

>>Using var
int b = a + 1;

>>Creating array
int arr = {1,2,3.5,7}

>>Creating string
string str = "Hello, World from double quoted string!"
string str2 = 'Hello, World from single quoted string!'
```

#### Booleans

All normal booleans (true, false) are here, represented by either the word "**true**" or "**false**" (this is changed in lexer to 1 and 0 respectively). Dio also has special boolean, maybe, which is either 1 or 0 (determined in the parser - same "line" different result).

#### Array / String indexing

String and number arrays are index both from 0 to length-1 as is standard in programming languages, although they can have additive property when trying to change value.

```py
>>Both works for num arrays and strings

int a = {1,4,2,6}

>>Updates property at index 1 to 2
a[1] = 2;

>> {1.0, 2.0, 2.0, 6.0}
STD->out(a)

>>rewrites index 2 to 1st number from array and expands the array to fit the other numbers
a[2] = {3,4,5}

>> {1.0, 2.0, 3.0, 4.0, 5.0, 6.0}
STD->out(a)

```

### Functions

```py
>>Declare (public or private)
public def name()::void
    >>code
end

public def withParams(type : name, type2 : name2 ...)::void
    >>they can have any amount of inputs
end

>>call
nameSpace->name()
nameSpace->withParams(a, 10) >> example, use variable and 10

>*
NOTE: if namespace is same as current parsed part, function can be called by just "name()"
without the nameSpace->... More about namespaces in `middle-processor` part of this documentation
*<
```

> Note: type can be any type that variable can be declared with (float, string...)

Private functions may only be used in the same namespace while public may be used anywhere

#### Function Return Types

Functions can return values, they must return a value of the type specified. If no type is specified `::void` is being used as default value.

```py

def a()::int
    return 7;
end

def b()::string
    return "something"
end

def c()
    >>return can't be used!
end
```

#### Function chain functions

Traditionally in programming, you can used functions as inputs and they get interpreted as a value. This language does not support that (at least yet*), instead there is chaining which always places result as first input of the next function and moves all inputs that are already in the function. This is used mostly to assign values to variables that can then be used later.

```py
def a()::int
    return 7
end

def b(int : a)::void
    STD->out(a)
end

def c(int : a)::int
    return a + 1
end

int retVal = a():c()
b(retVal)

>>Writes out 8, because chain functions pair together so "a" returns 7 which then "c" adds 1 making it 8
```

#### Unknown input type

If you ever want to get any type of input, write type "any" with this type it's possible to get any input type (int, float, string...), you should use function "type" with it returning string representation of the type that you got as a input.

```py
def a(any : b)
    string typeName = type(b)
    STD->out(typeName)
end

a(10)
a("Hello, World!")

>>Write out "FLOAT" and then "STRING"
```

### Control Flow

#### WHILE Loops

```py
int i = 0;
while(i < 10)
    i = i + 1
    STD->out(i)
end

>>outputs 1 -> 10
```

#### FOR Loops

```py
for (int i = 0; i < 10; i = i + 1)
    STD->out(i)
end

>>outputs 0 -> 9
```

##### Break and Continue

Break and continue are keywords in Dio. Break prematurely ends loops. Continue stops current iteration of loop and start the next one if there should be next one.

##### Loops with walrus operators, increments and loopers

> Note: All these can be used elsewhere but I believe this is where they shine the most.

```py
>>Walrus operators

for (int i = 0; i < 10; i += 1) >> will become i = i + 1
    STD->out(i)
end

for (int i = 10; i > 0; i -= 1) >> will become i = i - 1
    STD->out(i)
end

>*

All walrus operators:

+=
-=
*=
/=

*<

>>Increment / decrement

for (int i = 0; i < 10; i = i++) >> will become i = i + 1
    STD->out(i)
end

for (int i = 10; i > 0; i = i--) >> will become i = i - 1
    STD->out(i)
end

>>Loopers

for (int i = 0; i < 10; i+++) >> will become i = i + 1
    STD->out(i)
end

for (int i = 10; i > 0; i+++) >> will become i = i - 1
    STD->out(i)
end

```

#### Branching

As in standart languages:
If -> elseif -> else

```py

if (condition)
>>code
elseif (condition)
>>code
else
>>code
end
```

##### Condition Operators

Dio uses standard operators:

- == (comparison)
- >= (greater or equal than)
- > (greater than)
- <= (less than or equal to)
- < (less than)
- || (binary logical operator OR)
- && (binary logical operator AND)
- ! (unary logical operator NOT)
- -or (binary logical operator OR)
- -and (binary logical operator AND)
- -not (unary logical operator NOT)

#### Goto

Goto-s are not not recommend to be used, they might have some specific use cases, they were added as 'first feature'. Goto also has to be created in the same codeblock as it's trying to be called in, it will pop out some general error.

```py

>>this is without any condition

::gotoName::

>>code

goto ::gotoName::


>> goto with condition

::gotoName::

>>code

goto (condition) ::gotoName::
```

> NOTE: if you don't use condition, it will run always

### Enums and Structs

This language has support for both enums and structs.

#### Enums

```py
typedef enum EnumTest{
    ONE=1,
    TWO,
    THREE,
}

int a = test->EnumTest->THREE + 1

STD->out(test->EnumTest->ONE) >> 1.0
STD->out(EnumTest->TWO) >> 2.0
STD->out(a) >> 4.0

STD->out(test->EnumTest->1) >> ONE
```

Thanks to enums being done in the runtime you can translate values of enums to string representation. This also works with variables.

#### Structs

**They for now cannot be used as a input type for functions.**

```py
typedef struct StructTest{
    int id = 1,
    string name = "Name",
}

>>struct var creation
@StructTest a;
STD->out(a:id) >> prints 1.0 as it's the default value
a:id = 17 - 2 >> changes ID different value (15)
STD->out(a:id)
a:name = "Dave" >> changes name to different value

STD->out(a:id + 1) >>struct member is used in binary operator
```

All structs have to have default values in them, no default values will throw out errors.

### Standard Library

Standard library uses the namespace of STD. To get STD to you project you have to include it with **#include \<STD\>**

#### out(something : anyType)::void

```py
int a = 5
STD->out(a)
```

Out is print function that prints out the variables or what you put into it.

#### length(something : string/intArr)::int

```py
int a = {1,2,3}

int len = STD->length(a)

STD->out(len)
```

Length returns the integer length of array type variables (string or number array).

#### error(text : string)::void

```py
int a = {1,2,3}

int index = 4
int len = STD->length(a)

if (index > len)
   STD->error("out of bounds")
end
```

Raises error, similarly as the language does errors. This makes the program instantly exit with some error code.

#### warning(text : string)::void

```py
int a = 10

if (a <= 20) 
   STD->warning("the number needs to be >= 20")
end
```

Raises warning, this only writes out text but does not stop executing other code.

#### exec(text : string)::void

```py
STD->exec("echo DIO")
```

Executes shell commands.

#### input(text : string)::string

```py
string a = STD->input("enter a phrase: ")

STD->out(a)
```

Writes out the text input and takes input, which is then returned as what the user writes.

#### type(var : any)::string

```py
int a = {1,2,3}

string b = STD->type(a)

STD->out(b)
```

Returns string variable based on what's passed in.

#### exit()::void

```py
STD->out("foo")

>> Exiting.
STD->exit()

STD->out("bar")
```

Immediately stops the execution in parser.c with printing out "Exiting." and returning code 0 to the OS.

### middle-processor

Middle processor is kind of middle ware used to add code or change how lexing works. This is imitating (in a way\*) pre-processor from C (or that's the idea behind itq*). All mid processor calls are prefixed with '#'.

#### include

- Takes argument of file.
- Adds the file into the program you're making, this is used to import to other file for multi-file support.
- Any import of STD library has to be in between of "<>", so ti looks like: #include \<STD\>

#### def and use

- `#def *name*: *valid dio code*` this makes macro which can be used with command `#use *name*`

#### specific OS code

- Using `#WIN *valid dio code*` will make this piece of code run only and only on windows
- Using `#LINUX *valid dio code*` will make this piece of code run only and only on linux
- Using `#APPLE *valid dio code*` will make this piece of code run only on apple devices (Mac, iOS, possibly that watch thingy if terminal emulator exists..)
- Using `#FREEBSD *valid dio code*` will make this piece of code run only and only on freeBSD
- Using `#ANDROID *valid dio code*` will make this piece of code run only and only on Android
- Using `#WEB *valid dio code*` will make this piece of code run only and only in the WebApp version

#### Pragma

##### Once

- declaring "#pragma once" at the start of the programme it'll make it so it can be loaded only once

#### namespace

Namespaces changes the "name" before using "->" when calling functions, one file can have more namespaces and they apply to code under them.After namespace you have to add the namespace name. This can be used as:

file main.dio:

```py
namespace main
>>code
```

file side.dio:

```py
namespace side
>>code
```

When you import it with #include side.dio, you'll be able to use side functions.

### Special Variables

These work in similar way as macros, except they are used with prefix "$". They are SIMILAR as if you used some macro except they don't need anything else to be invoked than **$** + **name**.

#### $PLATFORM (string)

This will add tokens of values: ", PLATFORM-NAME (APPLE, ANDROID, LINUX...), "

```py
string platform = $PLATFORM

>>This can be also used in ifs etc.
```

#### $VERSION (string)

This will add tokens of values? ", VERSION-NUMBERS (0.1.0, 1.0.0, etc.), "

```py
string version = $VERSION
```
