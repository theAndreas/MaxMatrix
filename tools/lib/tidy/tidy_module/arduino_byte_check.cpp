// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "arduino_byte_check.h"

#include "clang/AST/TypeLoc.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/ASTMatchers/ASTMatchers.h"

namespace house {

void ArduinoByteCheck::registerMatchers(
    clang::ast_matchers::MatchFinder* finder) {
  using clang::ast_matchers::hasDeclaration;
  using clang::ast_matchers::hasName;
  using clang::ast_matchers::isExpansionInSystemHeader;
  using clang::ast_matchers::loc;
  using clang::ast_matchers::typedefNameDecl;
  using clang::ast_matchers::typedefType;
  using clang::ast_matchers::typeLoc;
  using clang::ast_matchers::unless;
  // A typedef and a using of the global namespace alike: TypedefNameDecl is
  // both.
  finder->addMatcher(
      typeLoc(
          loc(typedefType(hasDeclaration(typedefNameDecl(hasName("::byte"))))),
          unless(isExpansionInSystemHeader()))
          .bind("byte"),
      this);
}

void ArduinoByteCheck::check(
    clang::ast_matchers::MatchFinder::MatchResult const& result) {
  auto const* const written = result.Nodes.getNodeAs<clang::TypeLoc>("byte");
  diag(written->getBeginLoc(),
       "Arduino's 'byte' says nothing of what it holds: uint8_t for a number, "
       "the project's type of a byte for raw data (coding-style.md T-17)");
}

}  // namespace house
