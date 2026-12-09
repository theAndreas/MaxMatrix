// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief A reference that copies, as `std::reference_wrapper`, for gnu++11
 *        without the standard library.
 */

#ifndef MAXMATRIX_SRC_UTILITY_REFERENCE_WRAPPER_H_
#define MAXMATRIX_SRC_UTILITY_REFERENCE_WRAPPER_H_

#include "MaxMatrixAttributes.h"

namespace max_matrix {
namespace internal {

/*!
 * \brief A reference to a `Referred` that is never null and owns nothing.
 *
 * It is meant for a member that refers to an object another owns, as
 * coding-style.md FN-15 asks: a `Referred&` member takes the assignment from
 * the class, and a `Referred*` leaves open whether it may be null. Inside it is
 * a pointer, 2 bytes on the Uno.
 *
 * It binds an lvalue only, never a temporary, which would be gone before the
 * first use. Assigning one rebinds it, as in the standard; to write through
 * it, use get().
 *
 * \tparam Referred The type referred to, `const` for a reference that cannot
 *                  write.
 *
 * \stddiff No `operator()`, no constructor from a reference_wrapper of another
 *          type, and no `ref()` or `cref()`: nothing in the library needs them.
 *          The address is taken with `&`, not as `std::addressof()` takes it,
 *          as no class of the project overloads unary `&`.
 */
/*
 * MaxMatrix's own, by coding-style.md M-3: avr-gcc brings no <functional>, and
 * MaxMatrix depends on neither the ETL nor Utl, whose utl::reference_wrapper
 * this follows (roadmap.md items 28 and 41).
 */
template <typename Referred>
class reference_wrapper {
 public:
  using type = Referred; /*!< The type referred to. */

  /*!
   * \brief Makes a reference to `object`.
   *
   * Implicit, as in the standard, so that a member is initialized from the
   * object itself.
   *
   * \param[in] object The object, an lvalue.
   */
  // NOLINTNEXTLINE(runtime/explicit): as std
  constexpr reference_wrapper(Referred& object) : pointer_{&object} {}

  /*!
   * \brief Deleted: a temporary would be gone before the first use.
   *
   * \note Deleted rather than left out, so that a reference to `Referred const`
   *       cannot bind a temporary through the `Referred const&` of the
   *       constructor above.
   */
  // NOLINTNEXTLINE(runtime/explicit): never called
  reference_wrapper(Referred&&) = delete;

  /*! \brief Returns the object referred to. */
  MAXMATRIX_NODISCARD constexpr Referred& get() const { return *pointer_; }

  /*!
   * \brief Returns the object referred to, so that it passes as a `Referred&`.
   *
   * Implicit, as in the standard, for a function that takes a `Referred&`.
   */
  constexpr operator Referred&() const { return *pointer_; }

 private:
  Referred* pointer_;
};

}  // namespace internal
}  // namespace max_matrix

#endif  // MAXMATRIX_SRC_UTILITY_REFERENCE_WRAPPER_H_
