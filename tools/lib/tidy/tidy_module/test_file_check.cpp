// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_file_check.h"

#include <memory>
#include <string>
#include <vector>

#include "clang/AST/Decl.h"
#include "clang/AST/DeclCXX.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/ASTMatchers/ASTMatchers.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Lex/MacroArgs.h"
#include "clang/Lex/PPCallbacks.h"
#include "clang/Lex/Preprocessor.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/StringRef.h"

namespace house {
namespace {

// The macros of GoogleTest that define a test: each takes its suite, or its
// fixture, first and its name second.
constexpr llvm::StringRef kTests[]{"TEST",   "GTEST_TEST", "TEST_F",
                                   "TEST_P", "TYPED_TEST", "TYPED_TEST_P"};

// The macros of GoogleTest that declare at namespace scope beside the tests,
// as a test file needs them for its suites: their instances, the types of a
// typed suite, its registration, and the leave to have no instance.
constexpr llvm::StringRef kSuiteMacros[]{
    "INSTANTIATE_TEST_SUITE_P", "INSTANTIATE_TYPED_TEST_SUITE_P",
    "TYPED_TEST_SUITE", "TYPED_TEST_SUITE_P", "REGISTER_TYPED_TEST_SUITE_P",
    "GTEST_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST",
    // Their names before GoogleTest 1.10, which it still takes.
    "INSTANTIATE_TEST_CASE_P", "INSTANTIATE_TYPED_TEST_CASE_P",
    "TYPED_TEST_CASE", "TYPED_TEST_CASE_P", "REGISTER_TYPED_TEST_CASE_P"};

// The prefix by which GoogleTest leaves a test out, the one underscore a name
// may have.
constexpr llvm::StringRef kDisabled{"DISABLED_"};

// The folders of the three levels of test, testing.md TS-33: a test file
// elsewhere, as one of a project not yet moved into them, is not checked.
constexpr llvm::StringRef kLevels[]{"/test/unit/", "/test/multi_unit/",
                                    "/test/component/"};

// The words of a name that say nothing of what a test shows, testing.md TS-7.
constexpr llvm::StringRef kEmptyWords[]{"Test", "Tests", "Works", "Correct",
                                        "Correctly"};

bool IsTest(llvm::StringRef macro) { return llvm::is_contained(kTests, macro); }

// The text of `line` of `file`, without the white space around it; a line
// above the last, as the start of the next one is its end.
llvm::StringRef LineText(clang::SourceManager const& sources,
                         clang::FileID file, unsigned line) {
  clang::SourceLocation const start{sources.translateLineCol(file, line, 1U)};
  clang::SourceLocation const end{
      sources.translateLineCol(file, line + 1U, 1U)};
  return llvm::StringRef{sources.getCharacterData(start),
                         sources.getFileOffset(end) -
                             sources.getFileOffset(start)}
      .trim();
}

// Whether the comment that ends on `last` is a test's block of testing.md
// TS-38: `/*!` and `*/` each on a line of their own, a first line between them
// that starts with "Test that", and a line of the star alone before the first
// step, the first line that starts with `- `.
bool InTheForm(clang::SourceManager const& sources, clang::FileID file,
               unsigned last) {
  if (last <= 1U || LineText(sources, file, last) != "*/") {
    return false;
  }
  unsigned first{last - 1U};
  unsigned step{0U};
  while (first > 1U && LineText(sources, file, first).starts_with("*")) {
    if (LineText(sources, file, first).starts_with("* - ")) {
      step = first;
    }
    --first;
  }
  bool const opened{LineText(sources, file, first) == "/*!"};
  bool const starts_so{
      LineText(sources, file, first + 1U).starts_with("* Test that ")};
  bool const steps_apart{step == 0U ||
                         LineText(sources, file, step - 1U) == "*"};
  return opened && starts_so && steps_apart;
}

// Whether `name`, in camel case, has one of kEmptyWords as a word of its own:
// "IsTestable" has none, "TestsTheEdge" has one.
bool HasEmptyWord(llvm::StringRef name) {
  bool found{false};
  size_t start{0};
  while (start < name.size()) {
    size_t end{start + 1};
    while (end < name.size() && !llvm::isUpper(name[end])) {
      ++end;
    }
    found = found || llvm::is_contained(kEmptyWords, name.slice(start, end));
    start = end;
  }
  return found;
}

// The macros of GoogleTest expanded in the main file, handed to the check.
class Callbacks : public clang::PPCallbacks {
 public:
  Callbacks(TestFileCheck& check, clang::SourceManager const& source_manager)
      : check_{check}, source_manager_{source_manager} {}

  void MacroExpands(clang::Token const& name,
                    clang::MacroDefinition const& /*definition*/,
                    clang::SourceRange /*range*/,
                    clang::MacroArgs const* args) override {
    clang::IdentifierInfo const* const identifier{name.getIdentifierInfo()};
    clang::SourceLocation const location{name.getLocation()};
    if (identifier == nullptr || !location.isFileID() ||
        !source_manager_.isInMainFile(location)) {
      return;
    }
    llvm::StringRef const macro{identifier->getName()};
    if (!IsTest(macro) && !llvm::is_contained(kSuiteMacros, macro)) {
      return;
    }
    // The suite and the name of a test; a macro of a suite counts by its place
    // alone.
    std::vector<llvm::StringRef> arguments;
    unsigned const count{args == nullptr || !IsTest(macro)
                             ? 0U
                             : args->getNumMacroArguments()};
    for (unsigned index{0}; index < count; ++index) {
      clang::Token const* const first{args->getUnexpArgument(index)};
      bool const single{first->isNot(clang::tok::eof) &&
                        (first + 1)->is(clang::tok::eof)};
      clang::IdentifierInfo const* const word{first->getIdentifierInfo()};
      arguments.push_back(single && word != nullptr ? word->getName()
                                                    : llvm::StringRef{});
    }
    check_.Expanded(name, arguments);
  }

 private:
  TestFileCheck& check_;
  clang::SourceManager const& source_manager_;
};

}  // namespace

void TestFileCheck::registerPPCallbacks(
    clang::SourceManager const& source_manager,
    clang::Preprocessor* preprocessor,
    clang::Preprocessor* /*module_expander*/) {
  source_manager_ = &source_manager;
  preprocessor->addPPCallbacks(
      std::make_unique<Callbacks>(*this, source_manager));
}

void TestFileCheck::registerMatchers(clang::ast_matchers::MatchFinder* finder) {
  finder->addMatcher(clang::ast_matchers::translationUnitDecl().bind("unit"),
                     this);
}

void TestFileCheck::check(
    clang::ast_matchers::MatchFinder::MatchResult const& result) {
  if (IsTestFile()) {
    // Its declarations are checked at its end, when all macros of GoogleTest
    // are known.
    unit_ = result.Nodes.getNodeAs<clang::TranslationUnitDecl>("unit");
  }
}

void TestFileCheck::onEndOfTranslationUnit() {
  if (unit_ != nullptr && IsTestFile()) {
    CheckDeclarations(*unit_);
  }
  unit_ = nullptr;
  expansions_.clear();
}

void TestFileCheck::Expanded(clang::Token const& name,
                             std::vector<llvm::StringRef> const& arguments) {
  if (!IsTestFile()) {
    return;
  }
  clang::SourceLocation const location{name.getLocation()};
  expansions_.insert(location.getRawEncoding());
  if (IsTest(name.getIdentifierInfo()->getName())) {
    CheckComment(location);
    if (arguments.size() == 2U) {
      CheckName(location, arguments[0], arguments[1]);
    }
  }
}

bool TestFileCheck::IsTestFile() const {
  if (source_manager_ == nullptr) {
    return false;
  }
  clang::OptionalFileEntryRef const main{
      source_manager_->getFileEntryRefForID(source_manager_->getMainFileID())};
  if (!main) {
    return false;
  }
  llvm::StringRef const path{main->getName()};
  bool const in_a_level{llvm::any_of(
      kLevels, [path](llvm::StringRef level) { return path.contains(level); })};
  return in_a_level &&
         (path.ends_with("Test.cpp") || path.ends_with("_test.cpp"));
}

void TestFileCheck::CheckComment(clang::SourceLocation test) {
  clang::SourceManager const& sources{*source_manager_};
  clang::FileID const file{sources.getFileID(test)};
  unsigned line{sources.getSpellingLineNumber(test)};
  llvm::StringRef above;
  // The line above, past a NOLINTNEXTLINE or a clang-format switch, which
  // stand right above what they are for and say nothing of it.
  bool directive{true};
  while (directive && line > 1U) {
    --line;
    above = LineText(sources, file, line);
    directive =
        above.starts_with("// NOLINT") || above.starts_with("// clang-format");
  }
  // A line of its own that is a comment: `//`, or a line of a block, which
  // starts with `*` or `/*`; not code with a comment behind it.
  bool const commented{above.starts_with("//") || above.starts_with("*") ||
                       above.starts_with("/*")};
  if (directive || !commented) {
    diag(test,
         "a test without its comment on the line above, a block /*! ... */ "
         "that says what its name cannot (testing.md TS-38)");
  } else if (!InTheForm(sources, file, line)) {
    diag(test,
         "a test not documented in the form of testing.md TS-38: a block "
         "/*! ... */ whose first line starts with 'Test that'");
  }
}

void TestFileCheck::CheckName(clang::SourceLocation test, llvm::StringRef suite,
                              llvm::StringRef name) {
  if (!suite.empty() && !suite.ends_with("Test")) {
    diag(test,
         "a suite named '%0': name it after what it tests and Test, as "
         "ClampTest (testing.md TS-7)")
        << suite;
  }
  llvm::StringRef const enabled{
      name.starts_with(kDisabled) ? name.drop_front(kDisabled.size()) : name};
  if (!name.empty() && (enabled.contains('_') || HasEmptyWord(enabled))) {
    diag(test,
         "a test named '%0': name it as a sentence of what it shows, without "
         "an underscore and without Test, Works or Correct (testing.md TS-7)")
        << name;
  }
}

void TestFileCheck::CheckDeclarations(clang::DeclContext const& context) {
  clang::SourceManager const& sources{*source_manager_};
  for (clang::Decl const* const declaration : context.decls()) {
    clang::SourceLocation const location{declaration->getLocation()};
    clang::SourceLocation const expansion{sources.getExpansionLoc(location)};
    if (declaration->isImplicit() || !sources.isWrittenInMainFile(expansion)) {
      continue;
    }
    if (auto const* const nested =
            llvm::dyn_cast<clang::NamespaceDecl>(declaration)) {
      CheckDeclarations(*nested);
      continue;
    }
    if (auto const* const linkage =
            llvm::dyn_cast<clang::LinkageSpecDecl>(declaration)) {
      CheckDeclarations(*linkage);
      continue;
    }
    // An empty declaration, a `;` alone, declares nothing; what a macro of
    // GoogleTest declares is the test's or its suite's. A using-declaration
    // is reported once, not again for the name it brings in.
    bool const declares_nothing{llvm::isa<clang::EmptyDecl>(declaration) ||
                                llvm::isa<clang::UsingShadowDecl>(declaration)};
    bool const by_google_test{location.isMacroID() &&
                              expansions_.contains(expansion.getRawEncoding())};
    if (declares_nothing || by_google_test) {
      continue;
    }
    if (llvm::isa<clang::StaticAssertDecl>(declaration)) {
      diag(expansion,
           "a static_assert beside the tests: it is a test of its own, inside "
           "a test (testing.md TS-16 and TS-36)");
      continue;
    }
    std::string what{"a declaration"};
    auto const* const named{llvm::dyn_cast<clang::NamedDecl>(declaration)};
    if (named != nullptr && !named->getDeclName().isEmpty()) {
      what = "'" + named->getNameAsString() + "'";
    }
    diag(expansion,
         "%0 declared beside the tests: a test file holds only its tests; "
         "its fixture, helpers, constants, aliases and the table of cases of a "
         "parameterized suite lie in a header of test/support/fixtures/ "
         "(testing.md TS-36)")
        << what;
  }
}

}  // namespace house
