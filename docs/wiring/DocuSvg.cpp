// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief A picture as SVG text, for the pictures in docs/wiring/.
 *
 * Written by hand rather than with a library: the pictures need three shapes,
 * and the text is checked into the repository, so it has to come out the same
 * on every host.
 */

#include "DocuSvg.h"

#include <stdint.h>

#include <sstream>
#include <string>

namespace {

/* DocuSvg Parameter */
constexpr char kFont[] = "Helvetica, Arial, sans-serif";
constexpr int32_t kArrowHeadLength{10};
constexpr int32_t kArrowHeadHalfWidth{6};

}  // namespace

// FN-16: the size of the picture and its top, as SVG names them;
// wiring/pictures fails on a picture that changes
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
DocuSvg::DocuSvg(uint16_t width, uint16_t height, int32_t top)
    : width_{width}, height_{height}, top_{top} {
  AddRect({0, top_}, {width_, height_}, {"#ffffff", "none", 0});
}

std::string DocuSvg::GetDocument() const {
  std::ostringstream document;

  document << R"(<svg xmlns="http://www.w3.org/2000/svg" width=")" << width_
           << "\" height=\"" << height_ << "\" viewBox=\"0 " << top_ << " "
           << width_ << " " << height_ << "\" font-family=\"" << kFont
           << "\">\n"
           << body_.str() << "</svg>\n";
  return document.str();
}

void DocuSvg::AddRect(DocuPoint corner, DocuSize size, DocuPaint const& paint) {
  body_ << "  <rect x=\"" << corner.x << "\" y=\"" << corner.y << "\" width=\""
        << size.width << "\" height=\"" << size.height << "\" rx=\""
        << static_cast<uint16_t>(paint.radius) << "\" fill=\"" << paint.fill
        << "\" stroke=\"" << paint.stroke << "\" stroke-width=\"2\"/>\n";
}

void DocuSvg::AddText(DocuPoint at, std::string const& text,
                      DocuFont const& font) {
  body_ << "  <text x=\"" << at.x << "\" y=\"" << at.y << "\" font-size=\""
        << static_cast<uint16_t>(font.size) << "\" fill=\"" << font.fill
        << "\" text-anchor=\"" << font.anchor << "\""
        << (font.bold ? " font-weight=\"bold\"" : "") << ">" << text
        << "</text>\n";
}

void DocuSvg::AddArrow(DocuPoint from, int32_t to_x, int32_t thickness,
                       char const* colour) {
  int32_t const from_x{from.x};
  int32_t const y{from.y};
  int32_t const direction{(to_x < from_x) ? 1 : -1};
  int32_t const head_base{to_x + (direction * kArrowHeadLength)};

  body_ << "  <line x1=\"" << from_x << "\" y1=\"" << y << "\" x2=\""
        << head_base << "\" y2=\"" << y << "\" stroke=\"" << colour
        << "\" stroke-width=\"" << thickness << "\"/>\n";
  body_ << "  <polygon points=\"" << to_x << "," << y << " " << head_base << ","
        << (y - kArrowHeadHalfWidth) << " " << head_base << ","
        << (y + kArrowHeadHalfWidth) << "\" fill=\"" << colour << "\"/>\n";
}
