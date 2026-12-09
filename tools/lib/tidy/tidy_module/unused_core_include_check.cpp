// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "unused_core_include_check.h"

#include <memory>
#include <string>
#include <utility>

#include "clang/AST/DeclCXX.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/TypeLoc.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/ASTMatchers/ASTMatchers.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Lex/MacroInfo.h"
#include "clang/Lex/PPCallbacks.h"
#include "clang/Lex/Preprocessor.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/Support/Path.h"

namespace house {
namespace {

// The includes of the main file and the macros it names, handed to the check.
class Callbacks : public clang::PPCallbacks {
 public:
  Callbacks(UnusedCoreIncludeCheck& check,
            clang::Preprocessor const& preprocessor)
      : check_{check}, preprocessor_{preprocessor} {}

  void InclusionDirective(clang::SourceLocation hash,
                          clang::Token const& /*include*/, llvm::StringRef name,
                          bool /*angled*/,
                          clang::CharSourceRange /*name_range*/,
                          clang::OptionalFileEntryRef file,
                          llvm::StringRef /*search_path*/,
                          llvm::StringRef /*relative_path*/,
                          clang::Module const* /*module*/, bool /*imported*/,
                          clang::SrcMgr::CharacteristicKind /*kind*/) override {
    check_.Included(hash, name, file);
  }
  void MacroExpands(clang::Token const& name,
                    clang::MacroDefinition const& definition,
                    clang::SourceRange /*range*/,
                    clang::MacroArgs const* /*args*/) override {
    Macro(name, definition);
  }
  void Defined(clang::Token const& name,
               clang::MacroDefinition const& definition,
               clang::SourceRange /*range*/) override {
    Macro(name, definition);
  }
  void Ifdef(clang::SourceLocation /*location*/, clang::Token const& name,
             clang::MacroDefinition const& definition) override {
    Macro(name, definition);
  }
  void Ifndef(clang::SourceLocation /*location*/, clang::Token const& name,
              clang::MacroDefinition const& definition) override {
    Macro(name, definition);
  }
  // A macro named in the body of a #define, `#define kOn HIGH`, as defined
  // where the body is written: a parameter of the macro names none.
  void MacroDefined(clang::Token const& name,
                    clang::MacroDirective const* directive) override {
    clang::MacroInfo const* const defined{directive->getMacroInfo()};
    for (clang::Token const& token : defined->tokens()) {
      clang::IdentifierInfo const* const identifier{token.getIdentifierInfo()};
      if (identifier == nullptr ||
          llvm::is_contained(defined->params(), identifier)) {
        continue;
      }
      clang::MacroInfo const* const info{
          preprocessor_.getMacroInfo(identifier)};
      if (info != nullptr) {
        check_.Named(name.getLocation(), info->getDefinitionLoc());
      }
    }
  }

 private:
  // A macro that is not defined, as an include guard where it is tested, has
  // no place it comes from.
  void Macro(clang::Token const& name,
             clang::MacroDefinition const& definition) {
    clang::MacroInfo const* const info{definition.getMacroInfo()};
    if (info != nullptr) {
      check_.Named(name.getLocation(), info->getDefinitionLoc());
    }
  }

  UnusedCoreIncludeCheck& check_;
  clang::Preprocessor const& preprocessor_;
};

}  // namespace

// The list is misc-include-cleaner's, read as that check reads it: a header
// is one of it if its real path ends in a match of one of the patterns.
UnusedCoreIncludeCheck::UnusedCoreIncludeCheck(
    llvm::StringRef name, clang::tidy::ClangTidyContext* context)
    : ClangTidyCheck{name, context} {
  auto const& options = context->getOptions().CheckOptions;
  auto const found = options.find("misc-include-cleaner.IgnoreHeaders");
  if (found == options.end()) {
    return;
  }
  llvm::SmallVector<llvm::StringRef, 8> patterns;
  llvm::StringRef{found->getValue().Value}.split(patterns, ';', -1, false);
  for (llvm::StringRef pattern : patterns) {
    pattern = pattern.trim();
    if (pattern.empty()) {
      continue;
    }
    std::string anchored{pattern.str()};
    if (!pattern.ends_with("$")) {
      anchored += "$";
    }
    llvm::Regex regex{anchored};
    std::string error;
    if (!regex.isValid(error)) {
      configurationDiag(
          "invalid pattern '%0' in misc-include-cleaner.IgnoreHeaders: %1")
          << pattern << error;
      continue;
    }
    core_.push_back(std::move(regex));
  }
}

void UnusedCoreIncludeCheck::registerPPCallbacks(
    clang::SourceManager const& source_manager,
    clang::Preprocessor* preprocessor,
    clang::Preprocessor* /*module_expander*/) {
  source_manager_ = &source_manager;
  preprocessor->addPPCallbacks(
      std::make_unique<Callbacks>(*this, *preprocessor));
}

void UnusedCoreIncludeCheck::registerMatchers(
    clang::ast_matchers::MatchFinder* finder) {
  using clang::ast_matchers::declRefExpr;
  using clang::ast_matchers::functionDecl;
  using clang::ast_matchers::isDefinition;
  using clang::ast_matchers::isExpansionInMainFile;
  using clang::ast_matchers::memberExpr;
  using clang::ast_matchers::typeLoc;
  using clang::ast_matchers::unresolvedLookupExpr;
  using clang::ast_matchers::usingDecl;
  // A function, a variable or a constant; a member, as of an object whose
  // type another header names; the definition of a function the core
  // declares, as setup() or yield(), whose linkage its declaration gives; a
  // type; a call in a template whose overload is chosen where it is
  // instantiated; a using-declaration.
  finder->addMatcher(declRefExpr(isExpansionInMainFile()).bind("ref"), this);
  finder->addMatcher(memberExpr(isExpansionInMainFile()).bind("member"), this);
  finder->addMatcher(
      functionDecl(isExpansionInMainFile(), isDefinition()).bind("definition"),
      this);
  finder->addMatcher(typeLoc(isExpansionInMainFile()).bind("type"), this);
  finder->addMatcher(
      unresolvedLookupExpr(isExpansionInMainFile()).bind("lookup"), this);
  finder->addMatcher(usingDecl(isExpansionInMainFile()).bind("using"), this);
}

void UnusedCoreIncludeCheck::check(
    clang::ast_matchers::MatchFinder::MatchResult const& result) {
  if (used_ || includes_.empty()) {
    return;
  }
  auto const& nodes = result.Nodes;
  if (auto const* const ref = nodes.getNodeAs<clang::DeclRefExpr>("ref")) {
    NamedDeclaration(ref->getLocation(), ref->getDecl());
    NamedDeclaration(ref->getLocation(), ref->getFoundDecl());
  } else if (auto const* const member =
                 nodes.getNodeAs<clang::MemberExpr>("member")) {
    NamedDeclaration(member->getMemberLoc(), member->getMemberDecl());
  } else if (auto const* const definition =
                 nodes.getNodeAs<clang::FunctionDecl>("definition")) {
    NamedDeclaration(definition->getLocation(), definition);
  } else if (auto const* const lookup =
                 nodes.getNodeAs<clang::UnresolvedLookupExpr>("lookup")) {
    for (clang::NamedDecl const* const decl : lookup->decls()) {
      NamedDeclaration(lookup->getNameLoc(), decl);
    }
  } else if (auto const* const using_decl =
                 nodes.getNodeAs<clang::UsingDecl>("using")) {
    for (clang::UsingShadowDecl const* const shadow : using_decl->shadows()) {
      NamedDeclaration(using_decl->getLocation(), shadow);
    }
  } else if (auto const* const type = nodes.getNodeAs<clang::TypeLoc>("type")) {
    // A type with const or volatile is a qualified TypeLoc, whose type the
    // matcher does not visit on its own: the pointee of __FlashStringHelper
    // const*, the type F() gives.
    clang::UnqualTypeLoc const unqualified{type->getUnqualifiedLoc()};
    clang::Decl const* decl{nullptr};
    if (auto const tag = unqualified.getAs<clang::TagTypeLoc>()) {
      decl = tag.getDecl();
    } else if (auto const alias = unqualified.getAs<clang::TypedefTypeLoc>()) {
      decl = alias.getDecl();
    } else if (auto const used = unqualified.getAs<clang::UsingTypeLoc>()) {
      decl = used.getDecl();
    } else if (auto const specialization =
                   unqualified.getAs<clang::TemplateSpecializationTypeLoc>()) {
      decl = specialization.getTypePtr()->getTemplateName().getAsTemplateDecl();
    } else {
      // Any other kind of type names no declaration of its own: a pointer or
      // a reference, whose pointee is a TypeLoc of its own, or a builtin.
    }
    NamedDeclaration(type->getBeginLoc(), decl);
  } else {
    // Every matcher binds one of the above.
  }
}

void UnusedCoreIncludeCheck::onEndOfTranslationUnit() {
  if (!used_) {
    for (Include const& include : includes_) {
      diag(include.hash,
           "included header %0 is not used: the file names nothing that a "
           "header of misc-include-cleaner.IgnoreHeaders declares "
           "(coding-style.md F-5)")
          << include.name << clang::FixItHint::CreateRemoval(include.line);
    }
  }
  includes_.clear();
  in_core_.clear();
  used_ = false;
}

// Only an include of the main file, which this check reads as clang-tidy reads
// the main file alone, and one the main file asks to keep, as
// misc-include-cleaner reads a pragma: on the line of the include.
void UnusedCoreIncludeCheck::Included(clang::SourceLocation hash,
                                      llvm::StringRef name,
                                      clang::OptionalFileEntryRef file) {
  if (!file || !source_manager_->isWrittenInMainFile(hash)) {
    return;
  }
  if (!Listed(*file)) {
    return;
  }
  llvm::StringRef const rest{source_manager_->getCharacterData(hash)};
  llvm::StringRef const text{rest.take_until([](char c) { return c == '\n'; })};
  if (text.contains("IWYU pragma: keep") ||
      text.contains("IWYU pragma: export")) {
    return;
  }
  // The whole line, its end of line too, where it has one: the last line of a
  // file may not.
  clang::FileID const file_id{source_manager_->getFileID(hash)};
  unsigned const line{source_manager_->getSpellingLineNumber(hash)};
  unsigned const length{static_cast<unsigned>(
      text.size() + (rest.size() > text.size() ? 1U : 0U))};
  clang::CharSourceRange const whole_line{clang::CharSourceRange::getCharRange(
      source_manager_->translateLineCol(file_id, line, 1),
      hash.getLocWithOffset(static_cast<int>(length)))};
  includes_.push_back(
      {hash, whole_line, llvm::sys::path::filename(name).str()});
}

void UnusedCoreIncludeCheck::Named(clang::SourceLocation use,
                                   clang::SourceLocation location) {
  if (!used_ && source_manager_->isInMainFile(use) && InCore(location)) {
    used_ = true;
  }
}

// Any declaration of it counts: the core may declare a function that a file
// of its own defines again.
void UnusedCoreIncludeCheck::NamedDeclaration(clang::SourceLocation use,
                                              clang::Decl const* decl) {
  if (decl == nullptr) {
    return;
  }
  if (auto const* const shadow = llvm::dyn_cast<clang::UsingShadowDecl>(decl)) {
    NamedDeclaration(use, shadow->getTargetDecl());
  }
  for (clang::Decl const* const redecl : decl->redecls()) {
    Named(use, redecl->getLocation());
  }
}

bool UnusedCoreIncludeCheck::Listed(clang::FileEntryRef file) const {
  llvm::StringRef const path{file.getFileEntry().tryGetRealPathName()};
  return llvm::any_of(
      core_, [path](llvm::Regex const& core) { return core.match(path); });
}

bool UnusedCoreIncludeCheck::InCore(clang::SourceLocation location) {
  if (location.isInvalid()) {
    return false;
  }
  clang::FileID const file{
      source_manager_->getFileID(source_manager_->getExpansionLoc(location))};
  auto const known = in_core_.find(file);
  if (known != in_core_.end()) {
    return known->second;
  }
  bool in_core{false};
  if (clang::OptionalFileEntryRef const entry{
          source_manager_->getFileEntryRefForID(file)}) {
    in_core = Listed(*entry);
  }
  in_core_.insert({file, in_core});
  return in_core;
}

}  // namespace house
