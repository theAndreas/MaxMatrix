// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOOLS_TIDY_MODULE_TEST_FILE_CHECK_H_
#define TOOLS_TIDY_MODULE_TEST_FILE_CHECK_H_

#include <vector>

#include "clang-tidy/ClangTidyCheck.h"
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
 * - a declaration at namespace scope that no macro of GoogleTest makes: a
 *   fixture, a helper function, a constant, a table of cases, a type alias, a
 *   using-declaration or -directive, a namespace alias, a `static_assert`. A
 *   test file holds its tests alone; the rest lies in a header of
 *   `test/support/fixtures/`.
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
   * \brief Notes a macro of GoogleTest expanded in the main file at `name`,
   *        with the identifiers of its arguments, one per argument, empty
   *        where an argument is not a single identifier.
   */
  void Expanded(clang::Token const& name,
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

  clang::SourceManager const* source_manager_{nullptr};
  clang::TranslationUnitDecl const* unit_{nullptr};
  // Where each macro of GoogleTest was expanded in the main file, by the
  // location of its name: what such a macro declares has its expansion there.
  llvm::DenseSet<clang::SourceLocation::UIntTy> expansions_;
};

}  // namespace house

#endif  // TOOLS_TIDY_MODULE_TEST_FILE_CHECK_H_
