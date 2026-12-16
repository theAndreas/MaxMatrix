// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOOLS_TIDY_MODULE_TEST_FILE_CHECK_H_
#define TOOLS_TIDY_MODULE_TEST_FILE_CHECK_H_

#include <string>
#include <vector>

#include "clang-tidy/ClangTidyCheck.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"

namespace house {

/*!
 * \brief house-test-file: a test file holds its tests and nothing else, each
 *        with its comment and a name that says what it shows, testing.md
 *        TS-7, TS-36 and TS-38.
 *
 * A test file is a main file below `test/unit/`, `test/multi_unit/` or
 * `test/component/` whose name ends in `Test.cpp` or `_test.cpp`; any other
 * file passes, as a test of a project not yet moved into the levels of
 * TS-33. Reported in it:
 * - a declaration at namespace scope that no macro of GoogleTest makes, as a
 *   fixture, a helper function, a constant or a `static_assert`: the fixture
 *   and helpers of a test file lie in a header of `test/support/fixtures/`. A
 *   using-declaration, a using-directive, a namespace alias and a type alias
 *   pass, as they name what is declared elsewhere. So does a declaration that
 *   one test alone uses, the test right below it: one named outside itself
 *   only up to the end of that test's body, and in a macro of a suite, as an
 *   instance, only of that test's own suite before the next test. An overloaded
 * operator and a `PrintTo()` do not pass, as GoogleTest calls them from its own
 * templates, where a use is not seen. Whether the declaration could have stood
 * in the test's body is left to review.
 * - a test, `TEST` and its kin, whose line above, past a `NOLINTNEXTLINE` or a
 *   `clang-format` switch, is no comment of its own: a line that starts with
 *   `//`, or with a star or the opening of a block, as a block's lines do.
 * - a test whose comment is not the block of TS-38: a Doxygen block whose
 *   opening and end stand each on a line of its own, a first line between
 *   them that starts with "Test that", and a line of the star alone before the
 *   first step. What the block says is left to review.
 * - a test whose suite does not end in `Test`, or whose name has an underscore,
 *   which GoogleTest reserves, but for its prefix `DISABLED_`, or one of the
 *   words Test, Tests, Works, Correct and Correctly, which say nothing of what
 *   it shows.
 */
class TestFileCheck : public clang::tidy::ClangTidyCheck {
 public:
  using ClangTidyCheck::ClangTidyCheck;

  bool isLanguageVersionSupported(
      clang::LangOptions const& lang_opts) const override {
    return lang_opts.CPlusPlus;
  }
  void registerPPCallbacks(clang::SourceManager const& source_manager,
                           clang::Preprocessor* preprocessor,
                           clang::Preprocessor* module_expander) override;
  void registerMatchers(clang::ast_matchers::MatchFinder* finder) override;
  void check(
      clang::ast_matchers::MatchFinder::MatchResult const& result) override;
  void onEndOfTranslationUnit() override;

  /*!
   * \brief Notes a macro of GoogleTest expanded in the main file at `name`
   *        up to `end`, with the identifiers of its arguments, one per
   *        argument, empty where an argument is not a single identifier.
   */
  void Expanded(clang::Token const& name, clang::SourceLocation end,
                std::vector<llvm::StringRef> const& arguments);

 private:
  // Whether the main file is a test file, by its name.
  bool IsTestFile() const;
  // Reports a test whose line above is no comment, or one not in the form of
  // TS-38.
  void CheckComment(clang::SourceLocation test);
  // Reports a suite or a name of a test against TS-7.
  void CheckName(clang::SourceLocation test, llvm::StringRef suite,
                 llvm::StringRef name);
  // Reports each declaration below `context` that no macro of GoogleTest made,
  // into its namespaces.
  void CheckDeclarations(clang::DeclContext const& context);
  // Notes that the main file names `declaration` at `location`, and so the
  // classes and enumerations it is a member of.
  void Used(clang::SourceLocation location, clang::Decl const* declaration);
  // Whether one test alone uses `declaration`, the test right below it.
  bool UsedByOneTest(clang::Decl const& declaration) const;

  clang::SourceManager const* source_manager_{nullptr};
  clang::TranslationUnitDecl const* unit_{nullptr};
  // Where each macro of GoogleTest was expanded in the main file, by the
  // location of its name: what such a macro declares has its expansion there.
  llvm::DenseSet<clang::SourceLocation::UIntTy> expansions_;
  // A test, by the offset of its macro in the main file, and its suite.
  struct Test {
    unsigned begin;
    std::string suite;
  };
  // A macro of a parameterized or typed suite, as an instance or the list of
  // types, by the offsets of its expansion in the main file, and the suite.
  struct SuiteMacro {
    unsigned begin;
    unsigned end;
    std::string suite;
  };
  // The tests in the main file, in their order there.
  std::vector<Test> tests_;
  std::vector<SuiteMacro> suites_;
  // The offset in the main file of the end of each test's body.
  std::vector<unsigned> bodies_;
  // The offsets in the main file at which each declaration is named.
  llvm::DenseMap<clang::Decl const*, std::vector<unsigned>> uses_;
};

}  // namespace house

#endif  // TOOLS_TIDY_MODULE_TEST_FILE_CHECK_H_
