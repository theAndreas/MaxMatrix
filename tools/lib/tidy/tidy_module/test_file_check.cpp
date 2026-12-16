// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_file_check.h"

#include <algorithm>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "clang/AST/Decl.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/TypeLoc.h"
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
// as a test file needs them: the instances of a parameterized or typed suite.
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

// The declaration that stands for `declaration` in its uses: a template for
// its pattern and for what is instantiated of it, each declaration for its
// first, so that a use of a template and the template meet.
clang::Decl const* Key(clang::Decl const* declaration) {
  if (auto const* const pattern{
          llvm::dyn_cast<clang::TemplateDecl>(declaration)}) {
    declaration = pattern->getTemplatedDecl();
  } else if (auto const* const function{
                 llvm::dyn_cast<clang::FunctionDecl>(declaration)}) {
    if (clang::FunctionTemplateDecl const* const primary{
            function->getPrimaryTemplate()}) {
      declaration = primary->getTemplatedDecl();
    }
  } else if (auto const* const record{
                 llvm::dyn_cast<clang::ClassTemplateSpecializationDecl>(
                     declaration)}) {
    if (!record->isExplicitSpecialization()) {
      declaration = record->getSpecializedTemplate()->getTemplatedDecl();
    }
  } else if (auto const* const variable{
                 llvm::dyn_cast<clang::VarTemplateSpecializationDecl>(
                     declaration)}) {
    if (!variable->isExplicitSpecialization()) {
      declaration = variable->getSpecializedTemplate()->getTemplatedDecl();
    }
  } else {
    // Any other declaration stands for itself.
  }
  return declaration == nullptr ? nullptr : declaration->getCanonicalDecl();
}

// The declaration a type names, or none for a type that names none of its
// own, as a pointer, whose pointee is a TypeLoc of its own, or a builtin.
clang::Decl const* Named(clang::TypeLoc const& type) {
  clang::UnqualTypeLoc const unqualified{type.getUnqualifiedLoc()};
  clang::Decl const* named{nullptr};
  if (auto const tag = unqualified.getAs<clang::TagTypeLoc>()) {
    named = tag.getDecl();
  } else if (auto const alias = unqualified.getAs<clang::TypedefTypeLoc>()) {
    named = alias.getDecl();
  } else if (auto const specialization =
                 unqualified.getAs<clang::TemplateSpecializationTypeLoc>()) {
    named = specialization.getTypePtr()->getTemplateName().getAsTemplateDecl();
  } else {
    // A type of any other kind names no declaration of its own.
  }
  return named;
}

// Whether `declaration` is an overloaded operator or a PrintTo(), which
// GoogleTest calls from its own templates, as EXPECT_EQ calls operator==: a use
// there is not in the main file, so that one test may seem to use it alone.
bool CalledByGoogleTest(clang::Decl const& declaration) {
  clang::Decl const* function{&declaration};
  if (auto const* const pattern{
          llvm::dyn_cast<clang::FunctionTemplateDecl>(function)}) {
    function = pattern->getTemplatedDecl();
  }
  auto const* const called{llvm::dyn_cast<clang::FunctionDecl>(function)};
  return called != nullptr && (called->isOverloadedOperator() ||
                               (called->getIdentifier() != nullptr &&
                                called->getName() == "PrintTo"));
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
                    clang::SourceRange range,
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
    std::vector<llvm::StringRef> arguments;
    unsigned const count{args == nullptr ? 0U : args->getNumMacroArguments()};
    for (unsigned index{0}; index < count; ++index) {
      clang::Token const* const first{args->getUnexpArgument(index)};
      bool const single{first->isNot(clang::tok::eof) &&
                        (first + 1)->is(clang::tok::eof)};
      clang::IdentifierInfo const* const word{first->getIdentifierInfo()};
      arguments.push_back(single && word != nullptr ? word->getName()
                                                    : llvm::StringRef{});
    }
    check_.Expanded(name, range.getEnd(), arguments);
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
  using clang::ast_matchers::cxxMethodDecl;
  using clang::ast_matchers::declRefExpr;
  using clang::ast_matchers::hasName;
  using clang::ast_matchers::isDefinition;
  using clang::ast_matchers::isExpansionInMainFile;
  using clang::ast_matchers::memberExpr;
  using clang::ast_matchers::translationUnitDecl;
  using clang::ast_matchers::typeLoc;
  using clang::ast_matchers::unresolvedLookupExpr;
  finder->addMatcher(translationUnitDecl().bind("unit"), this);
  // What the main file names, to tell a declaration one test alone uses: a
  // function, a variable or a constant; a member; a type; a call in a
  // template whose overload is chosen where it is instantiated.
  finder->addMatcher(declRefExpr(isExpansionInMainFile()).bind("ref"), this);
  finder->addMatcher(memberExpr(isExpansionInMainFile()).bind("member"), this);
  finder->addMatcher(typeLoc(isExpansionInMainFile()).bind("type"), this);
  finder->addMatcher(
      unresolvedLookupExpr(isExpansionInMainFile()).bind("lookup"), this);
  // The body of each test, where what a test uses ends.
  finder->addMatcher(cxxMethodDecl(hasName("TestBody"), isDefinition(),
                                   isExpansionInMainFile())
                         .bind("body"),
                     this);
}

void TestFileCheck::check(
    clang::ast_matchers::MatchFinder::MatchResult const& result) {
  if (!IsTestFile()) {
    return;
  }
  auto const& nodes{result.Nodes};
  if (auto const* const unit{
          nodes.getNodeAs<clang::TranslationUnitDecl>("unit")}) {
    // Its declarations are checked at its end, when all uses are known.
    unit_ = unit;
  } else if (auto const* const ref{
                 nodes.getNodeAs<clang::DeclRefExpr>("ref")}) {
    Used(ref->getLocation(), ref->getDecl());
  } else if (auto const* const member{
                 nodes.getNodeAs<clang::MemberExpr>("member")}) {
    Used(member->getMemberLoc(), member->getMemberDecl());
  } else if (auto const* const type{nodes.getNodeAs<clang::TypeLoc>("type")}) {
    Used(type->getBeginLoc(), Named(*type));
    // What the type is, past an alias, as the specialization of a template it
    // names: a use of an alias is a use of what it stands for.
    Used(type->getBeginLoc(), type->getType()->getAsTagDecl());
  } else if (auto const* const lookup{
                 nodes.getNodeAs<clang::UnresolvedLookupExpr>("lookup")}) {
    for (clang::NamedDecl const* const candidate : lookup->decls()) {
      Used(lookup->getNameLoc(), candidate);
    }
  } else if (auto const* const body{
                 nodes.getNodeAs<clang::CXXMethodDecl>("body")}) {
    clang::SourceManager const& sources{*source_manager_};
    clang::SourceLocation const end{sources.getFileLoc(body->getEndLoc())};
    if (sources.isWrittenInMainFile(end)) {
      bodies_.push_back(sources.getFileOffset(end));
    }
  } else {
    // Every matcher binds one of the above.
  }
}

void TestFileCheck::onEndOfTranslationUnit() {
  if (unit_ != nullptr && IsTestFile()) {
    // A typed test's body is met once for its pattern and once for each
    // instance, at the same place.
    llvm::sort(bodies_);
    bodies_.erase(std::unique(bodies_.begin(), bodies_.end()), bodies_.end());
    CheckDeclarations(*unit_);
  }
  unit_ = nullptr;
  expansions_.clear();
  tests_.clear();
  suites_.clear();
  bodies_.clear();
  uses_.clear();
}

void TestFileCheck::Expanded(clang::Token const& name,
                             clang::SourceLocation end,
                             std::vector<llvm::StringRef> const& arguments) {
  if (!IsTestFile()) {
    return;
  }
  clang::SourceLocation const location{name.getLocation()};
  expansions_.insert(location.getRawEncoding());
  llvm::StringRef const macro{name.getIdentifierInfo()->getName()};
  unsigned const offset{source_manager_->getFileOffset(location)};
  // A macro of a suite names its suite first, but an instance, which names
  // its prefix first.
  size_t const suite{macro.starts_with("INSTANTIATE_") ? 1U : 0U};
  if (llvm::is_contained(kSuiteMacros, macro) && suite < arguments.size()) {
    suites_.push_back(SuiteMacro{offset, source_manager_->getFileOffset(end),
                                 arguments[suite].str()});
  }
  if (IsTest(macro)) {
    tests_.push_back(
        Test{offset, arguments.empty() ? std::string{} : arguments[0].str()});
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

void TestFileCheck::Used(clang::SourceLocation location,
                         clang::Decl const* declaration) {
  clang::SourceManager const& sources{*source_manager_};
  clang::SourceLocation const written{sources.getFileLoc(location)};
  if (!sources.isWrittenInMainFile(written)) {
    return;
  }
  unsigned const offset{sources.getFileOffset(written)};
  // A member is a use of its class too, as an enumerator is of its
  // enumeration: a class used by another test only through a member of it
  // is used there all the same.
  while (declaration != nullptr) {
    clang::Decl const* const key{Key(declaration)};
    if (key != nullptr) {
      uses_[key].push_back(offset);
    }
    // An instance of a partial specialization uses that specialization too.
    if (auto const* const instance{
            llvm::dyn_cast<clang::ClassTemplateSpecializationDecl>(
                declaration)}) {
      if (!instance->isExplicitSpecialization()) {
        if (auto const* const partial{llvm::dyn_cast_if_present<
                clang::ClassTemplatePartialSpecializationDecl*>(
                instance->getSpecializedTemplateOrPartial())}) {
          uses_[partial->getCanonicalDecl()].push_back(offset);
        }
      }
    }
    declaration = llvm::dyn_cast<clang::TagDecl>(declaration->getDeclContext());
  }
}

bool TestFileCheck::UsedByOneTest(clang::Decl const& declaration) const {
  clang::SourceManager const& sources{*source_manager_};
  unsigned const start{sources.getFileOffset(
      sources.getExpansionLoc(declaration.getBeginLoc()))};
  unsigned const last{sources.getFileOffset(
      sources.getExpansionRange(declaration.getEndLoc()).getEnd())};
  // The test right below the declaration, the end of its body, and the test
  // after it.
  auto const below{std::upper_bound(
      tests_.begin(), tests_.end(), start,
      [](unsigned offset, Test const& test) { return offset < test.begin; })};
  auto const found{uses_.find(Key(&declaration))};
  if (CalledByGoogleTest(declaration) || below == tests_.end() ||
      found == uses_.end()) {
    return false;
  }
  auto const body{
      std::upper_bound(bodies_.begin(), bodies_.end(), below->begin)};
  if (body == bodies_.end()) {
    return false;
  }
  unsigned const next{below + 1 == tests_.end()
                          ? std::numeric_limits<unsigned>::max()
                          : (below + 1)->begin};
  // A use serves that test from the end of the declaration to the end of the
  // test's body, as a constant that a type above the test takes; a use in a
  // macro of a suite, as the table of cases its instances take, only where
  // that is the test's own suite, before the next test.
  auto const serves{[this, last, below, body, next](unsigned offset) {
    auto const macro{llvm::find_if(suites_, [offset](SuiteMacro const& suite) {
      return offset >= suite.begin && offset <= suite.end;
    })};
    return macro == suites_.end()
               ? offset > last && offset <= *body
               : !below->suite.empty() && macro->suite == below->suite &&
                     macro->begin > last && macro->begin < next;
  }};
  // A use within the declaration itself, as a recursion or a member that
  // names another, is no use by a test.
  bool used{false};
  bool elsewhere{false};
  for (unsigned const offset : found->second) {
    if (offset < start || offset > last) {
      used = true;
      elsewhere = elsewhere || !serves(offset);
    }
  }
  return used && !elsewhere;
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
    // A using-declaration, a using-directive, a namespace alias and a type
    // alias name what is declared elsewhere, as the list of types of a typed
    // suite or the suite of death tests of a fixture.
    bool const declares_nothing{
        llvm::isa<clang::UsingDecl>(declaration) ||
        llvm::isa<clang::TypedefNameDecl>(declaration) ||
        llvm::isa<clang::UsingDirectiveDecl>(declaration) ||
        llvm::isa<clang::NamespaceAliasDecl>(declaration) ||
        llvm::isa<clang::EmptyDecl>(declaration)};
    bool const by_google_test{location.isMacroID() &&
                              expansions_.contains(expansion.getRawEncoding())};
    if (declares_nothing || by_google_test || UsedByOneTest(*declaration)) {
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
         "%0 declared beside the tests: a test file holds only its tests, its "
         "fixture and helpers lie in a header of test/support/fixtures/, and "
         "what one test alone uses but cannot declare in its body stands "
         "right above that test (testing.md TS-36)")
        << what;
  }
}

}  // namespace house
