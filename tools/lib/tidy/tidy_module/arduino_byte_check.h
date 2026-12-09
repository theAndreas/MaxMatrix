// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOOLS_TIDY_MODULE_ARDUINO_BYTE_CHECK_H_
#define TOOLS_TIDY_MODULE_ARDUINO_BYTE_CHECK_H_

#include "clang-tidy/ClangTidyCheck.h"

namespace house {

/*!
 * \brief house-arduino-byte: never Arduino's `byte`, coding-style.md T-17.
 *
 * Reported: every place the type `::byte` is written, the alias the Arduino
 * core declares in the global namespace for `uint8_t`, as a variable's, a
 * parameter's or a return type, a cast, a template argument, and where another
 * alias of it is declared; where that alias is used is not, as the rule asks
 * for the right type where the code names it. Reported once where a template
 * that writes it is instantiated more than once. Not reported: a `byte` of a
 * namespace, as `std::byte` or a project's own after its pattern, and one that
 * a using-declaration, `using ::byte;`, brings into a namespace, which is that
 * namespace's name for it; a name or a comment that contains the word; the
 * core's own declaration and uses, in a system header.
 *
 * No fix-it: whether the byte is a number, which takes `uint8_t`, or raw data,
 * which takes the project's type of a byte, only the author knows.
 */
class ArduinoByteCheck : public clang::tidy::ClangTidyCheck {
 public:
  using ClangTidyCheck::ClangTidyCheck;

  bool isLanguageVersionSupported(
      clang::LangOptions const& lang_opts) const override {
    return lang_opts.CPlusPlus;
  }
  void registerMatchers(clang::ast_matchers::MatchFinder* finder) override;
  void check(
      clang::ast_matchers::MatchFinder::MatchResult const& result) override;
};

}  // namespace house

#endif  // TOOLS_TIDY_MODULE_ARDUINO_BYTE_CHECK_H_
