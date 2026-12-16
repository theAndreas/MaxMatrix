# Testing the code

How MaxMatrix is tested: which kind of test proves what, at which level a test on the host
lies, how a test is named and written, and what the mock of the Arduino core may do. The code of a test follows
[coding-style.md](coding-style.md), but for the exceptions `test/.clang-tidy` makes and gives its
reasons for. Like coding-style.md, each rule has an id and says what checks it.

## Five kinds of test

| Kind | Where | Proves | Run by |
|---|---|---|---|
| **On the host** | `test/unit/`, `test/multi_unit/` and `test/component/`, the three levels below, GoogleTest against the mock in `test/mock/` | What the library computes: every function, every branch, every edge, and how its parts work together | `make tests`, `make unit`, `make clang`, `make cxx20`, `make sanitize`, `make coverage` |
| **What must not compile** | `test/compile_fail/*.cpp` | That a misuse is stopped by the compiler, with the message it names | `make tests`, `make cxx20` |
| **What must warn** | `test/compile_warn/*.cpp` | That a mistake the compiler only warns of, as a dropped result, is reported, with the warning it names, in every standard the library is built in | `make tests`, `make cxx20` |
| **Fuzzed** | `test/fuzz/*_fuzz.cpp`, libFuzzer under ASan and UBSan | That what reads bytes or text, a parser or a protocol, holds for every input, not only for those a test thought of | `make fuzz` |
| **On the target** | `examples/SelfCheck`, in simavr for the AVR | What only the target shows: the width of its `int`, text in its flash, the variants as its compiler builds them | `make self-check` |

Where host and target differ, a test on the host passes and the device fails. What differs, and
what catches it:

| Difference | Host | Smallest target | Caught by |
|---|---|---|---|
| Width of `int` | 32 bits | 16 bits | coding-style.md T-1 and T-19, a check in SelfCheck where it matters |
| Width of a pointer | 64 bits | 16 bits | coding-style.md T-9 |
| Width of `double` | 64 bits | 32 bits | coding-style.md H-7 |
| Constant data | in RAM | in flash, read by its own functions | the profile, SelfCheck |
| Compiler and standard | a recent GCC and clang | the target's, as avr-gcc 7.3 in C++11 | `make examples`, which alone sees what that compiler reports, as `warn_unused_result` through a cast (coding-style.md FN-10) |

| Id | Rule | Checked by |
|---|---|---|
| TS-1 | Every behaviour is tested on the host; the target checks only what the host cannot show. A check in SelfCheck that the host could make is a test on the host instead. | Review |
| TS-2 | A misuse that the compiler stops has a case in `test/compile_fail/`, whose line `// Expected: ...` names what only that stop says: the message of a `static_assert`, or the function that is not `constexpr` where a constant evaluation ends at it, as one a value that does not fit calls; a mistake an attribute makes the compiler warn of, as `MAXMATRIX_NODISCARD`, has one in `test/compile_warn/`, whose line names the warning. | `add_compile_fail_tests()`, `add_compile_warn_tests()` |
| TS-3 | A bug is fixed after a test that shows it fails, and the test stays. | Review |
| TS-4 | Every line, every branch and every condition of `src/` is reached by a unit test (TS-33): each condition of a decision shown to turn its outcome alone (MC/DC), as GCC measures it from version 14. The tests of the other levels do not count: they show how the parts work together, and a line only they reach is one no test of its own checks. The tests follow what the documentation promises, not what the code does; a line they miss is first a question whether the promise is complete, then one for a test. A branch no test can reach is a question about the code, not about the test; where the code keeps it, as a way out the hardware may take, it is excluded with `GCOVR_EXCL_LINE: `, or `GCOVR_EXCL_BR_LINE: ` for its branches and conditions alone, and the reason, and an exclusion without one fails. Tests that `CMakeLists.txt` does not build, as a backend's suite of its own, count as well, through `coverage_suites()` of `tools/project.sh`. A project brought in below this states what it reaches in `COVERAGE_MINIMUM` of `tools/project.sh`, lines, branches and conditions, and raises it as it reaches more. | `make coverage`, which runs the unit tests alone and fails on anything missed, or below `COVERAGE_MINIMUM` |
| TS-24 | Every test on the host passes under AddressSanitizer and UBSan as well, which find what a test passes by chance: a read beyond an array, an overflow of a signed type. There the tests of a program run in one process, in a random order and twice, not each alone as well (TS-17), so the first finding ends that program's run. | `make sanitize` |

## Three levels on the host

A test on the host lies at one of three levels, each in a folder of its own below `test/`, and
each level proves something the others do not. Which level a test belongs to is decided by what
it shows, not by what it links: a unit test may use the real `Clamp()` or `Bit`, and is still a
unit test as long as what it shows is the behaviour of its one unit.

| Level | Folder | Shows | Stands in for |
|---|---|---|---|
| **Unit** | `test/unit/`, mirroring `src/` | What one class or one family of functions does, through its API: each function, branch and edge | What has a time or hardware of its own, or a memory beyond the RAM: the clock, a pin, a bus, an EEPROM; the Arduino core, by the mock, as at every level. A unit of the library it works with is real, whether it has a state or not |
| **Multi-unit** | `test/multi_unit/` | What several units of the library do together, where the behaviour arises only from their work together, as a font drawn through the display | The edge alone, as the hardware; the units themselves are real |
| **Component** | `test/component/` | What a sketch sees of the library, a use case from end to end, through its public API alone | The Arduino core, by the mock |

Elsewhere the names mean other things: what the ISTQB calls a component test is a unit test
here, and Google's small, medium and large sort by cost, not by scope. These three are the
levels of the V-model, read for a library.

| Id | Rule | Checked by |
|---|---|---|
| TS-33 | Every test file lies in `test/unit/`, `test/multi_unit/` or `test/component/`. Each level is a program of its own, labelled in CTest with its name, so that `make unit` runs the unit tests alone, in seconds, while a change is written; `make tests` runs all. A level without a test has no folder. | `add_host_tests()` of `cmake/checks.cmake`, which fails on a test file in no level |
| TS-34 | A unit test shows one unit. It uses the real thing for each part of the library it works with, a value type, a function as `Clamp()`, a class with a state of its own as a buffer it is handed, and a fake only where the real thing has a time or hardware of its own, or a memory beyond the RAM: the clock, a pin, a bus, an EEPROM, a collaborator handed in that drives the hardware itself, as a display (H-3, TS-41). A fake of a part that has neither tests the unit against what the fake's author thinks the part does, not against the part. The Arduino core is the mock of `test/mock/` at every level, as the code calls it directly; a fake stands only for what the code is handed. A test whose behaviour arises only from the work of several units together is a multi-unit test, not a unit test with many fakes. | Review |
| TS-35 | Each use case the documentation promises, a section of the README or an example, has a component test that shows it on the host, against the mock and with the time set by the test; the example shows it on the target. | Review |

## The words for what stands in

What stands in for the real thing in a test is named by what it does, as Gerard Meszaros names
test doubles; the rules here use the words so.

| Word | What it is | Here |
|---|---|---|
| **Stub** | Gives the answers the test sets, and nothing more: a clock that returns the time it is told | Where a fake would be more than the test needs (TS-41) |
| **Fake** | Works as the real thing does, in a simpler way: a bus that keeps what is written to it in RAM | Where the real thing cannot be used (TS-41); in `test/support/fakes/` where tests of more than one file share it, with a test of its own (TS-37) |
| **Spy** | A stub or a fake that also records what the code did to it, for the test to read afterwards: the frames sent, the pins set | Where a call is itself what the code does, as a frame sent (TS-41); the mock of the core is a fake and a spy (TS-20) |
| **Mock** | Is told beforehand which calls to expect, and fails the test on any other, as gMock's `EXPECT_CALL` does | Not used: it checks the calls on the way, which change with each refactoring though the behaviour does not, and gMock's needs `virtual` (TS-41, C-6) |

## Files and names

| Id | Rule | Checked by |
|---|---|---|
| TS-5 | One unit test file per header, in the folder of `test/unit/` that mirrors the header's in `src/`, named as the class it tests and `Test`: `src/Text/MaxMatrixText.h` is tested in `test/unit/Text/MaxMatrixTextTest.cpp`, as its suite is `MaxMatrixTextTest`. A family of functions in lower case takes `_test`: `clamp.h` in `clamp_test.cpp`. A multi-unit or a component test is named after what it shows, `ScrollingTextTest.cpp`. CMake takes every such file below the three levels. Where one file grows past what reads at once, it is split by what its tests show, as `RingBufferPushTest.cpp` and `RingBufferWrapTest.cpp`, each with the suite of the class. A case of `test/compile_fail/` or `test/compile_warn/` is named after the misuse it shows, in the form of what it misuses, as its name is that of its test in CTest: of a class in upper camel case, `BitOfBool.cpp` for a `Bit` of a `bool`; of a family of functions or a macro in lower case, its words joined by `_`, `dropped_result.cpp` for a dropped result of a function marked `MAXMATRIX_NODISCARD`. | Review |
| TS-6 | A test lies in the library's namespace and an anonymous one inside it, as the skeleton's does. | Review |
| TS-7 | The suite is the entity and `Test`, the test is what it does, as a sentence in the third person: `TEST(ClampTest, LimitsAValueBelow)` reads "Clamp limits a value below". The name says what the test shows, not which function it calls: `RefusesAnElementWhenFull`, not `Push`. No underscore, which GoogleTest reserves; no "Test", "Works" or "Correct" in the name of a test. A suite of death tests ends in `DeathTest`, which GoogleTest runs first. | `house-test-file`, the form; whether the name says what the test shows by review |
| TS-8 | A test reaches the library through its API only, as a sketch does: no `friend`, no `#define private public`, no header of `internal` unless the test is of `internal`. | Review |
| TS-36 | A test file holds its tests and nothing else: `TEST`, `TEST_F`, `TEST_P`, `TYPED_TEST` and the macros that instantiate a suite, and a `using` or `typedef` that names what is declared elsewhere, as the list of types of a typed suite. Its fixture, its helpers and its constants lie in a header of `test/support/fixtures/`, at the path of the test file below it and named as the test file with `Fixture` for `Test`: `test/unit/Text/MaxMatrixTextTest.cpp` has `test/support/fixtures/unit/Text/MaxMatrixTextFixture.h`, `clamp_test.cpp` `clamp_fixture.h`; the class of a fixture is the suite, `MaxMatrixTextTest` (TS-7). One exception: what one test alone uses and its body cannot hold, as a template, or the table of cases that the instances of a parameterized suite of one test take, stands right above that test, so that the test is read without a second file open (TS-40); what its body can hold stays in its body. An overloaded operator and a `PrintTo()` are no such exception, as GoogleTest calls them from its own templates, where a second test's use is not seen. A test file then reads as the list of what the unit does, and stays short enough to read, and a folder of a level holds tests and nothing else. | `house-test-file`, which reports a declaration beside the tests in the folders of the levels, but for one that is named only up to the end of the body of the test right below it, or in a macro of that test's own suite, as its instances, before the next test; whether its body could hold it, and where the rest lies, by review |
| TS-37 | `test/support/` holds what the tests use beside them: the fixtures in `fixtures/` (TS-36), and what tests of more than one file share, a fake in `fakes/<Name>Fake.h`, the `PrintTo()` of the types of the library in `printers.h`, a matcher, a builder of test data. Its sources are part of every test program. A fake has a unit test of its own, in `test/unit/support/fakes/`, which shows that it behaves as what it stands for: a test against a fake that is wrong passes for the wrong reason. | `add_host_tests()`, Review |

## A test

| Id | Rule | Checked by |
|---|---|---|
| TS-38 | Each test has a Doxygen block right above it, `/*!` and ` */` each on a line of its own, whose first line starts with `Test that` and says what the test's name cannot: the case it takes, why that case, and what it expects, ` * Test that a period of 1 ms, whose half is 0, does not divide by it.` One form for every test, whatever its length, so that a file reads alike from its first test to its last; `/*!` though a test is not in the reference, as Doxygen reads no file of `test/`. Where a test takes more than one step, or its arrange is not plain from the code, the sentence is followed by a line ` *` and the steps and what is expected, one line each, starting with `- `. It does not repeat the code: a test of one call and one expectation has its sentence alone. | `house-test-file`, which finds a test without such a block in the folders of the levels; what it says by review |
| TS-39 | The tests of a file in the order a reader learns the unit: how it is made and what it starts with, then each function in the normal case, then the edges (TS-15), then what lies outside the contract (TS-25), then the wrong order of calls (TS-26), the death tests last. | Review |
| TS-9 | One behaviour per test. A test may check it with several expectations, but a second behaviour is a second test. | Review |
| TS-10 | Arrange, act, assert, in that order, each a paragraph of its own; no comment names them. | Review |
| TS-11 | `EXPECT_*` by default; `ASSERT_*` only where the rest of the test would make no sense, as an index after a size that is wrong. | Review |
| TS-12 | The value under test first, the expected second: `EXPECT_EQ(Clamp(42, 0, 10), 10)`. | Review |
| TS-13 | The expected value is written down, not computed: a test that computes it as the code does repeats the code's mistake. | Review |
| TS-14 | No logic in a test: no `if`, no loop over cases. A table of cases is a parameterized test, `TEST_P` with `INSTANTIATE_TEST_SUITE_P`, each case with a name. | Review |
| TS-15 | The edges are tested, each on its own: the least and the greatest value, one beyond each, empty and full, and an overflow where one can happen, as of the clock (H-2). | Review, `make coverage` |
| TS-16 | A `constexpr` function is also tested where the compiler computes it, with a `static_assert` in a test. | Review |
| TS-17 | A fixture only for what two tests or more set up alike. No state shared between tests: each test can run alone and in any order. | `gtest_discover_tests`, which runs each test alone; and each program run as a whole, shuffled and twice, by `add_host_tests()` |
| TS-40 | What the test depends on, the values that make its case, stands in the test, not in its fixture: a helper takes them as arguments and has a name that says what it makes, `FilledWith({1, 2, 3, 4})`. A test is read without the fixture open beside it. | Review |
| TS-41 | The unit under test uses the real thing where it can, a fake where the real thing has a time or hardware of its own, or a memory beyond the RAM, as an EEPROM, a stub where a fake would be more than the test needs, and checks the calls it made only where a call is itself what it does, as a frame sent or a pin set. A test checks the state it leaves and the value it returns, not the calls on the way, which change with every refactoring though the behaviour does not. The fake is handed in as the code hands in the hardware, by a parameter of the constructor or of a template (H-3); gMock for its matchers alone, as a mock needs `virtual` (C-6). | Review |
| TS-42 | A template is tested with each type its contract allows that behaves otherwise: an unsigned and a signed type, the least width and the widest, as `uint8_t`, `int8_t` and `uint32_t`, through `TYPED_TEST`. A test with `int` alone misses what the promotion of a `uint8_t` to `int` does (T-19). | Review |
| TS-43 | Each type of the library that a test compares has a `PrintTo()` in `test/support/printers.h`, so that a test that fails shows its value, not its bytes. | Review |
| TS-18 | Deterministic: no real time, no random number, no `sleep`. Time comes from the mock, set by the test. | Review |
| TS-25 | Each function of the API has a test with an argument outside its contract as well as one inside, where the contract says what happens then: the error it returns, the value it clamps to, the call it ignores. | Review |
| TS-26 | Calls with an order, as `Begin()` before `Update()`, are tested in the wrong one too: no `Begin()`, `Begin()` twice, `Update()` after `End()`. A state machine has a test for each transition, and one for each event that must change nothing. | Review |
## The mock of the Arduino core

| Id | Rule | Checked by |
|---|---|---|
| TS-19 | `test/mock/` gives what the library uses of the core, with the core's signatures and nothing more; it grows as the library comes to use more. | `make tests`, `make examples` |
| TS-20 | The mock records what the library does, as `Serial` its output, and lets the test set what the library reads, as the time of the clock or the level of a pin. It has no behaviour of its own beyond the core's. By the words above it is a fake and a spy, not a mock: it expects no call, and a test reads what it recorded. It keeps its name, as every project made from the template has the folder. | Review |
| TS-21 | A test resets what it set in the mock, or the fixture does: the next test starts from the core's state after reset. | Review |

## On the target

| Id | Rule | Checked by |
|---|---|---|
| TS-22 | A check of SelfCheck prints one line, `pass` or `FAIL` and what it checks, and the run ends with the number that failed; `SelfCheck.expected` is what a correct run prints. | `make self-check` |
| TS-23 | The input of a check is `volatile`, so that the target computes it and not the compiler. | Review |

## Fuzzed

| Id | Rule | Checked by |
|---|---|---|
| TS-28 | Code that reads bytes or text from outside, a parser, a protocol, a stored blob, has a fuzzer: `test/fuzz/<name>_fuzz.cpp` for a family of functions, `<Class>Fuzz.cpp` for a class, defining `LLVMFuzzerTestOneInput()`. | Review |
| TS-29 | A fuzzer states what must hold for every input and calls `std::abort()` where it does not; a crash, a read out of bounds and undefined behaviour are found by ASan and UBSan without a word of its own. | Review, `make fuzz` |
| TS-30 | A fuzzer starts each input from the same state: what one input leaves behind makes a crash that its own file does not replay. | Review |
| TS-31 | An input a fuzzer found to fail becomes a test on the host before it is fixed, and its file goes into `test/fuzz/corpus/<name>/`, so that the fuzzer starts from it. | Review |
