// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOOLS_TIDY_MODULE_UNUSED_CORE_INCLUDE_CHECK_H_
#define TOOLS_TIDY_MODULE_UNUSED_CORE_INCLUDE_CHECK_H_

#include <string>
#include <vector>

#include "clang-tidy/ClangTidyCheck.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/Support/Regex.h"

namespace house {

/*!
 * \brief house-unused-core-include: an include of the core's header that the
 *        file does not use, coding-style.md F-5.
 *
 * misc-include-cleaner leaves out every header that its option IgnoreHeaders
 * lists, used or not: the Arduino core's, its variants' and avr-libc's headers
 * of a part's registers, whose symbols a file takes from `Arduino.h` or
 * `<avr/io.h>` rather than from the header that declares them. So an
 * `#include "Arduino.h"` that a file does not use passes it. This check reads
 * the same list: an include in the main file of a header it names is
 * reported, unless the file names something that one of those headers
 * declares, as a function, a variable, a member, a type or a macro, `Serial`,
 * `F()`, `HIGH`, `A0` or `PORTB`; a macro tested by `#ifdef` or `defined()` or
 * named in the body of a `#define` counts as named, and so does the
 * definition of a function that one of them declares, as `setup()`, whose
 * linkage the core's declaration gives. A symbol of another header, as
 * `uint8_t` of `<stdint.h>`, does not count, though the core's header includes
 * it: misc-include-cleaner asks for that header itself.
 *
 * Not reported: an include whose line says `IWYU pragma: keep` or `IWYU
 * pragma: export`, which misc-include-cleaner reads as well, though not a block
 * of `begin_keep` and `end_keep`, which it reads too; one in a header that the
 * main file includes, which is read where it is the main file. Any header of
 * the list counts for any include of it: a file that includes both `Arduino.h`
 * and `<avr/io.h>` and names only a register passes with both.
 *
 * The fix-it removes the line of the include.
 */
class UnusedCoreIncludeCheck : public clang::tidy::ClangTidyCheck {
 public:
  UnusedCoreIncludeCheck(llvm::StringRef name,
                         clang::tidy::ClangTidyContext* context);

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

  /*! \brief Notes an include of the main file, whose line starts at `hash`. */
  void Included(clang::SourceLocation hash, llvm::StringRef name,
                clang::OptionalFileEntryRef file);
  /*!
   * \brief Notes that the main file names at `use` what is declared or
   *        defined at `location`.
   */
  void Named(clang::SourceLocation use, clang::SourceLocation location);

 private:
  struct Include {
    clang::SourceLocation hash;
    clang::CharSourceRange line;
    std::string name;
  };

  bool Listed(clang::FileEntryRef file) const;
  bool InCore(clang::SourceLocation location);
  void NamedDeclaration(clang::SourceLocation use, clang::Decl const* decl);

  std::vector<llvm::Regex> core_;
  clang::SourceManager const* source_manager_{nullptr};
  std::vector<Include> includes_;
  llvm::DenseMap<clang::FileID, bool> in_core_;
  bool used_{false};
};

}  // namespace house

#endif  // TOOLS_TIDY_MODULE_UNUSED_CORE_INCLUDE_CHECK_H_
