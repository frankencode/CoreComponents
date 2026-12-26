/*
 * Copyright (C) 2024 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 * A small guided tour through the Core library.
 * Build and run with ccbuild (see Core/tutorial.md).
 */

#include <cc/String>
#include <cc/str>
#include <cc/List>
#include <cc/File>
#include <cc/Dir>
#include <cc/LineSource>
#include <cc/Process>
#include <cc/exceptions>
#include <cc/stdio>

int main()
{
    using namespace cc;

    /*
     * Section 1: Strings
     * cc::String is a value-semantic, UTF-8 aware string container.
     */
    fout() << "--- Strings ---" << nl;

    String greeting = "Hello";
    String name = "Core";
    String hello = greeting + String{" "} + name;    // concatenation
    fout() << hello << nl;                           // "Hello Core"

    fout() << "Length: " << hello.count() << nl;     // length in characters

    // Sub-strings: copy() makes a deep copy, select() shares memory
    fout() << "First 5: " << hello.copy(0, 5) << nl;
    fout() << "Upper: " << hello.copy().upcased() << nl;

    // Splitting into pieces and joining a list back together
    List<String> words = String{"one,two,three"}.split(',');
    fout() << "Heard " << words.count() << " words, joined: " << String{words, "-"} << nl;

    // Number formatting and parsing (cc/str)
    fout() << "Decimal: " << dec(42) << ", Hex: " << hex(255) << nl;
    fout() << "Parsed: " << readNumber<int>("1234") << nl;

    // File paths are just strings with convenience methods
    String path = "/home/fme/report.txt";
    fout() << "File name: " << path.fileName()
           << ", suffix: " << path.fileSuffix()
           << ", base: " << path.sansFileSuffix() << nl;

    /*
     * Section 2: Formatted output
     */
    fout() << "--- Formatted output ---" << nl;

    // fout()/ferr() return a Format object. The pattern may contain "%%"
    // placeholders; each value inserted via << replaces the next placeholder
    // (or is appended if the pattern has no placeholders left).
    // The "nl" signal appends a newline, "flush" forces the output.
    int answer = 42;
    fout("Answer: %%") << answer << nl;

    /*
     * Section 3: File I/O
     */
    fout() << "--- File I/O ---" << nl;

    // One-shot helpers
    File::save("/tmp/cc-tutorial.txt", "Written by cc::File::save()\n");
    fout() << "Loaded back: " << File{"/tmp/cc-tutorial.txt"}.readAll().trimmed() << nl;

    // Stream-oriented API (File is an IoStream)
    File file { "/tmp/cc-tutorial.txt", FileOpen::ReadWrite };
    file.seek(0, Seek::End);          // move to the end of the file
    file.write("Appended via the stream API.\n");
    file.close();

    // Read the whole file at once or line by line
    for (String line: LineSource{File{"/tmp/cc-tutorial.txt"}})
        fout() << "  | " << line << nl;

    // Memory mapping large files (zero-copy access)
    String contents = File{"/tmp/cc-tutorial.txt"}.map();
    fout() << "Mapped size: " << contents.count() << " bytes" << nl;

    File::unlink("/tmp/cc-tutorial.txt");

    /*
     * Section 4: Directories
     */
    fout() << "--- Directories ---" << nl;

    Dir::create("/tmp/cc-tutorial-dir");
    for (String entry: Dir{"/tmp"}) {
        if (entry.startsWith("cc-tutorial"))
            fout() << "Found: " << entry << nl;
    }
    Dir::remove("/tmp/cc-tutorial-dir");

    /*
     * Section 5: Sub-processes
     */
    fout() << "--- Processes ---" << nl;

    // Run a sub-process and capture its output
    Process process { "echo child process" };
    String childOutput = process.output().readAll().trimmed();
    fout() << "Child said: " << childOutput << nl;
    fout() << "Exit status: " << process.wait() << nl;

    // Simple one-shot execution (blocks until the child terminates)
    Process::exec("true");

    /*
     * Section 6: Error handling
     */
    fout() << "--- Exceptions ---" << nl;

    try {
        File{"does not exist"}; // throws SystemError
    }
    catch (Exception &ex) {
        ferr() << "Caught: " << ex << nl;
    }

    return 0;
}