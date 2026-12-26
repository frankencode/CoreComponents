# Getting Started with the Core Library

A small tutorial for the `Core` library of CoreComponents: how to build
programs, do formatted I/O, handle files, strings, directories, processes
and errors.

The complete, runnable example used in this tutorial lives in
[`examples/tutorial.cc`](examples/tutorial.cc).

## Building a program with ccbuild

Before you can build anything, you need a copy of the CoreComponents
source tree (e.g. in `~/src/CoreComponents` — see the top-level
`README.md` for download options) and a build of the Core library itself.
The recommended way is the `ccbuild` build system, which is bootstrapped
directly from the source tree:

```
mkdir -p ~/build/CoreComponents
cd ~/build/CoreComponents
~/src/CoreComponents/bootstrap
./ccbuild -release ~/src/CoreComponents/Core   # builds the Core library
```

After this step your build directory contains `ccbuild` itself, the Core
library (`libCoreComponentsCore.so`) and its symlink `libCoreComponentsCore.so`.
Keep this build directory around — all your applications will be built
against it.

Every buildable directory in CoreComponents contains a `Recipe` file. A
single application recipe declares the application `name` and the
libraries it uses:

```
Application {
    name: myapp
    use: [ Core ]
}
```

Place your `.cc` sources next to the `Recipe` and build the directory
using the `ccbuild` from the build directory you created above:

```
mkdir -p ~/build/myapp && cd ~/build/myapp
~/build/CoreComponents/ccbuild ~/src/myapp
./myapp
```

ccbuild compiles all sources, links against the Core library
(`libCoreComponentsCore`) and takes care of include paths, C++23 mode and
shared library run paths automatically. Run `ccbuild --help` for options
such as `-release`, `-debug` or `-test` (build all tests in a directory).

(For directories containing a set of small single-unit programs — one
source file per tool — the recipe class is `Tools` instead, e.g.
`Core/tools/Recipe`.)

If you prefer to bypass ccbuild for a single program, you can also invoke
g++ directly, pointing it at the source tree's headers and your build
directory's library:

```
g++ -std=c++23 -D_GNU_SOURCE \
    -I~/src/CoreComponents/Core/src/include \
    -o myapp myapp.cc \
    -L~/build/CoreComponents -lCoreComponentsCore
```

## Program skeleton

Core code conventionally starts with `using namespace cc;` and reads
stdin/stdout through the standard stream objects:

```c++
#include <cc/stdio>

int main(int argc, char *argv[])
{
    using namespace cc;
    fout() << "Hello, world!" << nl;
    return 0;
}
```

`fout()` and `ferr()` (from `<cc/stdio>`) return a `Format` object bound to
the standard output/error stream. Everything sent to it with `<<` is
buffered and written out when the `Format` object is destroyed, or earlier
when you send the `flush` signal. The `nl` signal appends a newline:

```c++
int answer = 42;
fout("The answer is %%") << answer << nl;   // "The answer is 42"
```

The pattern may contain `%%` placeholders. Each value inserted via `<<`
is written into the next placeholder; values beyond the placeholders (or
any values when the pattern has none) are appended to the text. For error
messages use `ferr()`, which keeps diagnostics separate from program output.

### Reading from the command line

`<cc/Arguments>` parses `argc`/`argv` into options and items and reports
`-h`/`--help` and `-v`/`--version` via exceptions:

```c++
#include <cc/Arguments>
#include <cc/exceptions>
#include <cc/stdio>

// ...
try {
    List<String> items = Arguments{argc, argv}.read();
    for (String item: items)
        fout() << "Item: " << item << nl;
}
catch (HelpRequest &) {
    fout("Usage: %% [ITEM]...") << String{argv[0]}.fileName() << nl;
}
catch (Exception &ex) {
    ferr() << ex << nl;
    return 1;
}
```

For interactive input, read from `stdInput()`:

```c++
fout("Your name? ") << flush;
String name = stdInput().readAll().trimmed();
```

## Strings

`cc::String` (`<cc/String>`) is a value-semantic, UTF-8 aware, zero-terminated
string container. It converts automatically to/from `const char *`, so it
interoperates with POSIX APIs:

```c++
#include <cc/String>
#include <cc/List>

String a = "Hello";
String b = a + String{" "} + String{"Core"};  // "Hello Core" (concatenation)

long n = b.count();          // length in characters (not bytes!)
bool ok = b.contains("Core");
String upper = b.copy().upcased();
String head = b.copy(0, 5);  // deep copy of a sub-range
String part = b.select(0, 5); // zero-copy view onto b

b += "!";                    // append in place
b.replace("Hello", "Ahoy");  // replace all occurrences
```

Note the distinction between `copy()` (deep copy, owns its memory) and
`select()` (a cheap window into the parent string that keeps it alive).

### Splitting and joining

```c++
#include <cc/List>

List<String> words = String{"one,two,three"}.split(',');  // ["one", "two", "three"]
String joined = String{words, "-"};                        // "one-two-three"
```

### Number formatting and parsing

The free functions in `<cc/str>` convert numbers to strings and back:

```c++
#include <cc/str>

String d = dec(42);        // "42"
String h = hex(255);       // "FF"
String f = sci(3.14);      // exponential notation
double x = readNumber<double>("1.5e3");  // 1500.0
```

Any type can be sent to a `Format` — numbers, `String`s, `List`s, colors,
etc. are stringified automatically via `str()`.

### File paths

`String` doubles as a file path with convenience methods:

```c++
String path = "/home/fme/report.txt";
path.fileName();        // "report.txt"
path.fileSuffix();      // "txt"
path.sansFileSuffix();  // "/home/fme/report"
String abs = relativePath.absolutePathRelativeTo(currentDir);
String up  = path.cdUp();
```

## File and stream I/O

`cc::File` (`<cc/File>`) is a full I/O stream (`IoStream`) for regular
files. For quick one-shot operations use the static helpers:

```c++
File::save("/tmp/data.txt", "text\n");  // create or overwrite
String content = File::load("/tmp/data.txt");
bool exists = File::exists("/tmp/data.txt");
```

For streams, open a `File` object and use the `Stream` API:

```c++
File file { "/tmp/data.txt", FileOpen::ReadWrite };
file.seek(0, Seek::End);         // move to end of file (like O_APPEND)
file.write("more text\n");       // write a string
file.close();                    // optional: streams close on destruction
```

`FileOpen` is a bit mask (`ReadWrite`, `Create`, `Truncate`, `Append`, ...).
Note that `Append` alone does not create the file; use
`FileOpen::ReadWrite|FileOpen::Create` and seek to the end, or
`FileOpen::Overwrite` to start fresh.

Read a whole file, a fixed number of bytes, or transfer between streams:

```c++
String all = File{path}.readAll();       // read everything
String span = file.readSpan(128);        // read exactly 128 bytes
stdInput().transferTo(stdOutput());      // pipe data between streams
String mapped = File{path}.map();        // zero-copy mmap of the file
```

### Reading line by line

`<cc/LineSource>` wraps any stream and iterates over its lines, supporting
all line termination styles (`\n`, `\r\n`, `\r`):

```c++
#include <cc/LineSource>

for (String line: LineSource{File{path}})
    fout() << line << nl;
```

### Directories

`cc::Dir` (`<cc/Dir>`) iterates over directory entries, `cc::DirWalk`
(`<cc/DirWalk>`) walks the tree recursively:

```c++
#include <cc/Dir>

Dir::create("/tmp/mydir");
for (String entry: Dir{"/tmp"}) {
    if (entry.startsWith("mydir"))
        fout() << "Found: " << entry << nl;
}
Dir::remove("/tmp/mydir");
```

## Running sub-processes

`cc::Process` (`<cc/Process>`) starts sub-processes and gives access to
their standard streams. Its own streams (`input()`, `output()`, `error()`)
are connected to the child:

```c++
#include <cc/Process>

Process process { "echo child process" };
String output = process.output().readAll().trimmed();
int status = process.wait();     // wait for termination
```

For fine-grained control (custom working directory, environment, fd
redirection, signals) build a `Command` object (`<cc/Command>`) and start
the `Process` from it. `Process::exec("command")` is the convenience form
that blocks until the child terminates.

The current process environment is available via `Process::env()`,
`Process::cwd()` and friends.

## Error handling

Core uses C++ exceptions. System calls report failures through
`SystemError` and its subclasses (`<cc/SystemError>`, `<cc/exceptions>`);
user input problems raise `UsageError`, `-h` raises `HelpRequest`. The
idiomatic `main()` looks like this:

```c++
int main(int argc, char *argv[])
{
    using namespace cc;

    try {
        // ... program body, may throw ...
    }
    catch (HelpRequest &) {
        fout("Usage: ...") << ... << nl;
    }
    catch (Exception &ex) {
        ferr() << String{argv[0]}.fileName() << ": " << ex << nl;
        return 1;
    }

    return 0;
}
```

Exceptions carry a printable message (`ex.toString()`), so they can be
stringified directly into `fout()`/`ferr()`.

## Threads (preview)

`cc::Thread` (`<cc/Thread>`) runs a callable in a new thread of execution
and is designed to work together with the Core containers and streams:

```c++
#include <cc/Thread>

Thread thread { []{ /* worker code */ } };
thread.start();
// ...
thread.wait();
```

## Where to go from here

 * `Core/src/include/cc/` — all public headers, documented with Doxygen
   comments (run `doxygen Core/doc/core.doxy` to browse the API docs)
 * `Core/tools/` — small real-world tools (`cccat`, `cchexdump`, `ccsort`, ...)
 * `Core/tests/` — runnable usage examples for every major class
 * `Core/examples/tutorial.cc` — the complete program from this tutorial