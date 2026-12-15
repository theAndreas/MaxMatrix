# Host-side tests against the Arduino stand-in in test/mock/, built once per transfer path.
#
#   make tests      # cmake --workflow --preset default, and the presets clang, sanitize, coverage
#   make cxx20      # the same as C++20, by GCC and by clang: MAXMATRIX_CXX20
#   make avr        # the examples as the Uno runs them, in simavr: MAXMATRIX_AVR_TESTS
#
# In the root rather than under test/, so that compile_commands.json covers the library itself and
# the simulator can join later. The Arduino IDE and arduino-lint ignore the file. The presets come
# from the template; the warnings and their instrumentation from cmake/checks.cmake.
cmake_minimum_required(VERSION 3.25)
project(MaxMatrix LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
include(cmake/checks.cmake)
option(MAXMATRIX_AVR_TESTS "Build every example for the Uno and run it in simavr" OFF)

# The library and the mock are built as gnu++11, which is what avr-gcc compiles a sketch with, so a
# construct the Uno cannot take fails here too. Only the tests are C++17, because GoogleTest 1.17
# needs it. Under the presets cxx20 and clang-cxx20 all of it is C++20, as a newer core builds a
# sketch, which removes and changes what C++17 still allows, as an increment of a volatile.
if(MAXMATRIX_CXX20)
    set(LibraryStandard 20)
    set(TestStandard 20)
    set(CheckStandards c++20)
else()
    set(LibraryStandard 11)
    set(TestStandard 17)
    set(CheckStandards gnu++11 c++17)
endif()
set(CMAKE_CXX_STANDARD ${LibraryStandard})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# The template's warnings for everything built here, the library, the tests, the simulator and the
# control program, as the library is compiled with the same flags as the tests. Errors where
# CMAKE_COMPILE_WARNING_AS_ERROR is on, as the ci- presets and `make check` set it. The
# instrumentation of the presets sanitize and coverage likewise.
add_compile_options(${CHECK_WARNINGS} ${CHECK_INSTRUMENT})
add_link_options(${CHECK_INSTRUMENT})

find_package(GTest REQUIRED)
include(GoogleTest)
enable_testing()
# The programs of the unit tests, which `make unit` builds, the ones labelled unit: those of the library and of the host
# code beside it.
add_custom_target(unit_tests)

# The model of the MAX7219 chain, which the stand-in drives: our own code, so its headers are
# checked as every other of the tests.
add_library(Max7219Model STATIC test/model/Max7219.cpp)
# src/ for MaxMatrixAttributes.h alone, which marks a result that must not be dropped (FN-10) and needs nothing else.
target_include_directories(Max7219Model PUBLIC test/model src)

add_library(ArduinoMock STATIC test/mock/Arduino.cpp)
# SYSTEM, as the board takes the core it stands in for: neither the compiler nor clang-tidy
# reports what lies in its headers, as the core's binary.h and bitRead(), which are the core's
# and not this repository's. Its sources are compiled with every warning still.
target_include_directories(ArduinoMock SYSTEM PUBLIC test/mock)
target_link_libraries(ArduinoMock PUBLIC Max7219Model)
# The mock stands in for the AVR core, which the build names as arduino-cli does for a Uno.
target_compile_definitions(ArduinoMock PUBLIC ARDUINO_ARCH_AVR)

# The MAX7219 model on its own, once: it does not depend on the transfer path.
add_executable(Max7219Test test/unit/model/Max7219Test.cpp)
set_target_properties(Max7219Test PROPERTIES CXX_STANDARD ${TestStandard})
target_link_libraries(Max7219Test PRIVATE Max7219Model GTest::gtest_main)
# The root, so that a test includes what it shares as "test/support/...", as add_host_tests() of checks.cmake has it.
target_include_directories(Max7219Test PRIVATE ${PROJECT_SOURCE_DIR})
gtest_discover_tests(Max7219Test TEST_PREFIX "model/" NO_PRETTY_VALUES PROPERTIES LABELS unit)
add_dependencies(unit_tests Max7219Test)

# The simulator's hosts once as well, the web host and the serial port on TCP: they know neither the library nor the
# sketch, and the WebSocket half is tested on its own, without a network.
add_library(SimulatorHosts STATIC simulator/Host/SimulatorSocket.cpp simulator/Host/SimulatorWebHost.cpp
                                  simulator/Host/SimulatorWebSocket.cpp simulator/Host/SimulatorSerialHost.cpp
                                  simulator/Host/SimulatorFile.cpp)
# src/ for MaxMatrixAttributes.h alone, as for the model.
target_include_directories(SimulatorHosts PUBLIC simulator src)
foreach(Test SimulatorWebSocketTest SimulatorWebHostTest SimulatorSerialHostTest)
    add_executable(${Test} simulator/test/unit/Host/${Test}.cpp)
    set_target_properties(${Test} PROPERTIES CXX_STANDARD ${TestStandard})
    target_link_libraries(${Test} PRIVATE SimulatorHosts GTest::gtest_main)
    target_include_directories(${Test} PRIVATE ${PROJECT_SOURCE_DIR})
    # one port per test binary, and ctest runs every test of it as a process of its own
    gtest_discover_tests(${Test} TEST_PREFIX "simulator/" NO_PRETTY_VALUES
                         PROPERTIES LABELS unit RESOURCE_LOCK ${Test})
    add_dependencies(unit_tests ${Test})
endforeach()

# The rest of the simulator but main.cpp once too: it reads the model, never the library, so the transfer path makes no
# difference to it, and its tests need no sketch.
add_library(Simulator STATIC simulator/SimulatorOptions.cpp simulator/SimulatorPanel.cpp simulator/SimulatorTerminal.cpp
                             simulator/Web/SimulatorWeb.cpp simulator/SimulatorFrontEnd.cpp simulator/SimulatorRun.cpp)
target_include_directories(Simulator PUBLIC src)
target_link_libraries(Simulator PUBLIC SimulatorHosts ArduinoMock)
# read at run time, so that a change to the page needs a reload in the browser rather than a rebuild
target_compile_definitions(Simulator PRIVATE SIMULATOR_PAGE="${PROJECT_SOURCE_DIR}/simulator/Web/index.html")
add_executable(SimulatorTest simulator/test/unit/SimulatorOptionsTest.cpp simulator/test/unit/SimulatorPanelTest.cpp
                             simulator/test/unit/SimulatorTerminalTest.cpp simulator/test/unit/Web/SimulatorWebTest.cpp)
set_target_properties(SimulatorTest PROPERTIES CXX_STANDARD ${TestStandard})
target_link_libraries(SimulatorTest PRIVATE Simulator GTest::gtest_main)
target_include_directories(SimulatorTest PRIVATE ${PROJECT_SOURCE_DIR})
gtest_discover_tests(SimulatorTest TEST_PREFIX "simulator/" NO_PRETTY_VALUES PROPERTIES LABELS unit)
add_dependencies(unit_tests SimulatorTest)

# The control program, and its classes without a window once: they know neither the library nor the sketch. Its ports
# are tested against a pseudo terminal and against the simulator's serial host, on a port of its own.
add_subdirectory(control)
foreach(Test ControlCommandTest ControlLinkTest ControlSerialPortTest ControlTcpPortTest)
    add_executable(${Test} control/test/unit/${Test}.cpp)
    set_target_properties(${Test} PROPERTIES CXX_STANDARD ${TestStandard})
    target_link_libraries(${Test} PRIVATE Control SimulatorHosts GTest::gtest_main)
    target_include_directories(${Test} PRIVATE ${PROJECT_SOURCE_DIR})
    gtest_discover_tests(${Test} TEST_PREFIX "control/" NO_PRETTY_VALUES
                         PROPERTIES LABELS unit RESOURCE_LOCK ${Test})
    add_dependencies(unit_tests ${Test})
endforeach()

# The script of the simulator's page, against stand-ins for the DOM, the WebSocket and a board on Web Serial. Node is no
# part of the dev container's Dockerfile, so the test is left out where there is none; the CI runners have it.
find_program(NodeExecutable node)
if(NodeExecutable)
    add_test(NAME simulator/page COMMAND ${NodeExecutable} ${PROJECT_SOURCE_DIR}/simulator/test/PageTest.js
                                         ${PROJECT_SOURCE_DIR}/simulator/Web/index.html)
else()
    message(STATUS "node not found: the test simulator/page is left out")
endif()

# One library per variant: the two transfer paths are separate code, and the reports of MAXMATRIX_DEV_ERROR_DETECT
# are compiled in only where it is on.
# The tests of the library are unit tests (TS-33 of docs/testing.md), a file per header as in src/ (TS-5); their fixtures
# and what they share lie in test/support/. Not yet built by add_host_tests() of cmake/checks.cmake, which takes every
# test file below test/ and fails on one in no level, as those of the simulator, the control program and the model still
# are; the label and the target unit_tests are the ones it gives. A binary per folder of test/unit/ and variant: ctest
# runs every test as a process of its own, and each process registers every test of its binary before it runs one, which
# under the sanitizers took 121 ms with the 2031 tests of a variant in one binary, against 14 ms for the 41 of the
# model's.
set(MaxMatrixTestFolders Facade Command Font Interval Matrix Max7219 Text Utility)
set(MaxMatrixFacadeTests test/unit/MaxMatrixTest.cpp test/unit/MaxMatrixBatchTest.cpp test/unit/MaxMatrixErrorTest.cpp)
set(MaxMatrixCommandTests test/unit/Command/CommandTest.cpp)
set(MaxMatrixFontTests test/unit/Font/FontTest.cpp)
set(MaxMatrixIntervalTests test/unit/Interval/IntervalTest.cpp)
set(MaxMatrixMatrixTests test/unit/Matrix/PanelTest.cpp test/unit/Matrix/WiredTest.cpp)
set(MaxMatrixMax7219Tests test/unit/Max7219/ChainTest.cpp)
set(MaxMatrixTextTests test/unit/Text/TextTest.cpp)
set(MaxMatrixUtilityTests test/unit/Utility/BitTest.cpp test/unit/Utility/ByteTest.cpp test/unit/Utility/arrayTest.cpp
                          test/unit/Utility/reference_wrapperTest.cpp test/unit/Utility/spanTest.cpp)

function(add_maxmatrix_variant Variant)
    add_library(MaxMatrix-${Variant} STATIC ${LibrarySources})
    target_include_directories(MaxMatrix-${Variant} PUBLIC ${PROJECT_SOURCE_DIR}/src)
    target_compile_definitions(MaxMatrix-${Variant} PUBLIC ${ARGN})
    target_link_libraries(MaxMatrix-${Variant} PUBLIC ArduinoMock)

    # The support once per variant, its objects linked into every binary, the report of the det variant among them.
    add_library(MaxMatrixTestSupport-${Variant} OBJECT test/support/MaxMatrixTestSupport.cpp)
    set_target_properties(MaxMatrixTestSupport-${Variant} PROPERTIES CXX_STANDARD ${TestStandard})
    # the root, as for the tests of the model
    target_include_directories(MaxMatrixTestSupport-${Variant} PUBLIC ${PROJECT_SOURCE_DIR})
    target_link_libraries(MaxMatrixTestSupport-${Variant} PUBLIC MaxMatrix-${Variant} GTest::gtest)

    foreach(Folder ${MaxMatrixTestFolders})
        set(Test MaxMatrixTest-${Variant}-${Folder})
        add_executable(${Test} ${MaxMatrix${Folder}Tests})
        set_target_properties(${Test} PROPERTIES CXX_STANDARD ${TestStandard})
        target_link_libraries(${Test} PRIVATE MaxMatrixTestSupport-${Variant} GTest::gtest_main)
        # NO_PRETTY_VALUES keeps the names the tests give their parameters - /90 rather than the enum's /1.
        gtest_discover_tests(${Test} TEST_PREFIX "${Variant}/" NO_PRETTY_VALUES PROPERTIES LABELS unit)
        add_dependencies(unit_tests ${Test})
    endforeach()
endfunction()

# The examples and the simulator for a variant of the library.
function(add_simulator_variant Variant)
    # One simulator per example, the sketch compiled unchanged: as the Arduino IDE does, as C++ with Arduino.h
    # included first. gnu++11 like the library, so a sketch that would not build for the Uno fails here as well.
    foreach(Sketch ${Examples})
        get_filename_component(Example ${Sketch} NAME_WE)
        add_executable(Simulator-${Example}-${Variant} simulator/main.cpp ${Sketch})
        target_link_libraries(Simulator-${Example}-${Variant} PRIVATE MaxMatrix-${Variant} Simulator)
        # Every example for two seconds: it builds against the mock, and every frame it sends reaches the chain whole.
        # What it draws depends on the host's clock, so only Basics, which stands still at first, is compared.
        add_test(NAME ${Variant}/simulator/run/${Example} COMMAND Simulator-${Example}-${Variant} --for 2)
    endforeach()

    # Basics shows "Hi!" for its first two seconds; one second in, the panel of an FC-16 board has to read it.
    add_test(NAME ${Variant}/simulator/Basics
             COMMAND Simulator-Basics-${Variant} --for 1 --expect ${PROJECT_SOURCE_DIR}/simulator/Expected/Basics.txt)
    # Off 8080, where a developer's own simulator runs, and one variant at a time, since both need the port.
    add_test(NAME ${Variant}/simulator/web
             COMMAND bash ${PROJECT_SOURCE_DIR}/simulator/test/WebTest.sh $<TARGET_FILE:Simulator-Basics-${Variant}> 18080)
    set_tests_properties(${Variant}/simulator/web PROPERTIES RESOURCE_LOCK SimulatorWebPort)
    # SerialControl controlled the way the control page does it, on a port of its own.
    add_test(NAME ${Variant}/simulator/control
             COMMAND bash ${PROJECT_SOURCE_DIR}/simulator/test/ControlTest.sh $<TARGET_FILE:Simulator-SerialControl-${Variant}> 18082)
    set_tests_properties(${Variant}/simulator/control PROPERTIES RESOURCE_LOCK SimulatorControlPort)
    # SerialControl controlled the way the control program does it, over its Serial on a TCP port.
    add_test(NAME ${Variant}/simulator/tcp
             COMMAND bash ${PROJECT_SOURCE_DIR}/simulator/test/TcpTest.sh $<TARGET_FILE:Simulator-SerialControl-${Variant}> 18084)
    set_tests_properties(${Variant}/simulator/tcp PROPERTIES RESOURCE_LOCK SimulatorTcpPort)
endfunction()

# The library as the Arduino IDE builds it: everything under src/, each part in a folder of its own.
file(GLOB_RECURSE LibrarySources CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
file(GLOB Examples ${PROJECT_SOURCE_DIR}/examples/*/*.ino)
set_source_files_properties(${Examples} PROPERTIES LANGUAGE CXX COMPILE_OPTIONS "-include;Arduino.h")

add_maxmatrix_variant(bitbang)
# The fuzzer of Command, the one parser of what comes from outside (TS-28), against the library with bit banging: the
# transfer path makes no difference to the lines. Only with the preset fuzz, which `make fuzz` builds and runs.
add_fuzzers(DIRECTORY ${PROJECT_SOURCE_DIR}/test/fuzz LIBRARY MaxMatrix-bitbang)
add_maxmatrix_variant(spi MAXMATRIX_USE_SPI=1)
add_simulator_variant(bitbang)
add_simulator_variant(spi)
# With the reports on, once and without the simulators: the tests check every report, and the transfer path makes no
# difference to them.
add_maxmatrix_variant(det MAXMATRIX_DEV_ERROR_DETECT=1)
# Bit banging through digitalWrite(), as on every board but the AVR, which the host builds as an AVR otherwise: once and
# without the simulators, as the frames are the same.
add_maxmatrix_variant(portable MAXMATRIX_USE_PORT_REGISTERS=0)
# The library's own report, which prints on Serial: in a binary of its own, as the tests above define the report
# themselves to record it, and the default is linked only where nothing else defines it.
add_executable(MaxMatrixErrorReportTest test/unit/MaxMatrixErrorReportTest.cpp)
set_target_properties(MaxMatrixErrorReportTest PROPERTIES CXX_STANDARD ${TestStandard})
target_link_libraries(MaxMatrixErrorReportTest PRIVATE MaxMatrix-det GTest::gtest_main)
gtest_discover_tests(MaxMatrixErrorReportTest TEST_PREFIX "det/" PROPERTIES LABELS unit)
add_dependencies(unit_tests MaxMatrixErrorReportTest)

# What the compiler has to warn of, test/compile_warn/: in gnu++11, as a sketch is built, and in C++17, as the tests
# are; or in C++20 alone.
add_compile_warn_tests(DIRECTORY ${PROJECT_SOURCE_DIR}/test/compile_warn STANDARDS ${CheckStandards}
                       INCLUDES ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/test/mock ${PROJECT_SOURCE_DIR}/test/model)
# What must not compile, test/compile_fail/: make_array() given a value that does not fit, which stops the constant
# evaluation with a call of ValueOutOfRange(), and arguments in swapped places, which FN-16 of coding-style.md gives a
# type each; each case's "// Expected:" line names the message. In gnu++11, as a sketch is built, and in C++17, as the
# tests are; or in C++20 alone. The facade includes the core, so the mock and the model are on the path, as for
# test/compile_warn/.
add_compile_fail_tests(DIRECTORY ${PROJECT_SOURCE_DIR}/test/compile_fail STANDARDS ${CheckStandards}
                       INCLUDES ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/test/mock ${PROJECT_SOURCE_DIR}/test/model)

# The pictures in docs/wiring/ are drawn from the library and the model rather than by hand: DocuPictures writes them, and the
# test fails when one in docs/wiring/ is no longer what the library would draw. Once, as the transfer path does not matter.
add_executable(DocuPictures docs/wiring/DocuPictures.cpp docs/wiring/DocuSvg.cpp)
target_link_libraries(DocuPictures PRIVATE MaxMatrix-bitbang SimulatorHosts)
add_test(NAME wiring/pictures COMMAND DocuPictures --check ${PROJECT_SOURCE_DIR}/docs/wiring)

# The examples as the Uno runs them: the .elf avr-gcc makes of each, with bit banging and with SPI, in simavr against the
# MAX7219 model. Both transfer paths have to light what the one expectation of an example says, at a simulated time,
# which ends the same every run, so that a moving example is checked as well. Needs arduino-cli with the AVR core and
# simavr. Only with MAXMATRIX_AVR_TESTS, which `make avr` sets in a build of its own: the presets
# of the host would compile all examples twice each again, and their compiler flags, coverage or
# the sanitizers, do not reach avr-gcc anyway.
#
# SimulatorAvr itself is built wherever simavr is, so that the compilation database has it for
# clang-tidy and clangd; the tests need MAXMATRIX_AVR_TESTS as well, and fail without simavr.
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(Simavr IMPORTED_TARGET simavr)
endif()
if(Simavr_FOUND)
    add_executable(SimulatorAvr simulator/Avr/mainAvr.cpp simulator/Avr/SimulatorAvr.cpp)
    target_link_libraries(SimulatorAvr PRIVATE Simulator PkgConfig::Simavr)
    add_executable(SimulatorAvrTest simulator/test/unit/Avr/SimulatorAvrTest.cpp)
    set_target_properties(SimulatorAvrTest PROPERTIES CXX_STANDARD ${TestStandard})
    target_link_libraries(SimulatorAvrTest PRIVATE Simulator PkgConfig::Simavr GTest::gtest_main)
    gtest_discover_tests(SimulatorAvrTest TEST_PREFIX "simulator/" PROPERTIES LABELS unit)
    add_dependencies(unit_tests SimulatorAvrTest)
elseif(MAXMATRIX_AVR_TESTS)
    message(FATAL_ERROR "MAXMATRIX_AVR_TESTS needs simavr's library, see .devcontainer/apt-packages.txt")
endif()
if(MAXMATRIX_AVR_TESTS)
    find_program(ArduinoCli arduino-cli REQUIRED)

    # an example, the simulated seconds it runs for, and the --serial lines it is sent; its expectation is
    # simulator/Expected/EXAMPLE.txt, the same as for the simulator a sketch is built into, where there is one.
    # Sprites steps by delay() plus the time its frames take, which simavr's SPI takes longer for than bit banging, so
    # the two drift apart a step at a time; at 0.48 s, in the middle of a window of 0.45 to 0.51 s, both show the same.
    set(AvrRuns "Basics|1|" "ScrollText|2|" "Messages|3|" "Animation|1|" "Sprites|0.48|" "Shapes|2.5|" "Shutdown|5|" "Band|1|" "SerialControl|1|text=AVR")
    file(GLOB_RECURSE LibraryHeaders CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.h)
    set(AvrElfs)
    foreach(Transfer bitbang spi)
        set(TransferFlags)
        if(Transfer STREQUAL "spi")
            set(TransferFlags --build-property "compiler.cpp.extra_flags=-DMAXMATRIX_USE_SPI=1")
        endif()
        foreach(Run ${AvrRuns})
            string(REPLACE "|" ";" Run "${Run}")
            list(GET Run 0 Example)
            list(GET Run 1 Seconds)
            list(GET Run 2 Serial)
            set(Directory ${CMAKE_BINARY_DIR}/avr/${Transfer}/${Example})
            add_custom_command(OUTPUT ${Directory}/${Example}.ino.elf
                               COMMAND ${ArduinoCli} compile --fqbn arduino:avr:uno --library ${PROJECT_SOURCE_DIR}
                                       ${TransferFlags} --build-path ${Directory}/build --output-dir ${Directory}
                                       ${PROJECT_SOURCE_DIR}/examples/${Example}
                               DEPENDS ${PROJECT_SOURCE_DIR}/examples/${Example}/${Example}.ino ${LibrarySources}
                                       ${LibraryHeaders}
                               COMMENT "arduino-cli: ${Example} for the Uno, ${Transfer}")
            list(APPEND AvrElfs ${Directory}/${Example}.ino.elf)
            set(SerialArguments)
            if(Serial)
                set(SerialArguments --serial ${Serial})
            endif()
            add_test(NAME avr/${Transfer}/${Example}
                     COMMAND SimulatorAvr --elf ${Directory}/${Example}.ino.elf ${SerialArguments} --for ${Seconds}
                             --expect ${PROJECT_SOURCE_DIR}/simulator/Expected/${Example}.txt)
        endforeach()
        # SerialControl controlled as the page does, through the UART of the AVR; on a port of its own, one transfer
        # path at a time.
        add_test(NAME avr/${Transfer}/control
                 COMMAND bash ${PROJECT_SOURCE_DIR}/simulator/test/ControlTest.sh $<TARGET_FILE:SimulatorAvr> 18083
                         --elf ${CMAKE_BINARY_DIR}/avr/${Transfer}/SerialControl/SerialControl.ino.elf)
        set_tests_properties(avr/${Transfer}/control PROPERTIES RESOURCE_LOCK SimulatorAvrControlPort)
        add_test(NAME avr/${Transfer}/tcp
                 COMMAND bash ${PROJECT_SOURCE_DIR}/simulator/test/TcpTest.sh $<TARGET_FILE:SimulatorAvr> 18085
                         --elf ${CMAKE_BINARY_DIR}/avr/${Transfer}/SerialControl/SerialControl.ino.elf)
        set_tests_properties(avr/${Transfer}/tcp PROPERTIES RESOURCE_LOCK SimulatorAvrTcpPort)
    endforeach()
    add_custom_target(AvrExamples ALL DEPENDS ${AvrElfs})
endif()
