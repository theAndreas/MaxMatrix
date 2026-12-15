// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* What the tests of SimulatorWebSocketTest.cpp share: the frames of a browser,
 * and the examples of the standards. */
#ifndef MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_HOST_SIMULATORWEBSOCKETFIXTURE_H_
#define MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_HOST_SIMULATORWEBSOCKETFIXTURE_H_

#include <stddef.h>
#include <stdint.h>

#include <array>
#include <iomanip>
#include <ios>
#include <sstream>
#include <string>

#include "Host/SimulatorWebSocket.h"
#include "MaxMatrixAttributes.h"
#include "Utility/Bit.h"

using ByteBits = max_matrix::Bit<uint8_t>;
using SizeBits = max_matrix::Bit<size_t>;

/* the bit of the second byte that says the frame is masked */
constexpr uint8_t kMasked{0x80u};
constexpr uint8_t kByte{0xFFu};
constexpr uint8_t kBitsPerByte{8u};

inline std::string Sha1Hex(std::string const& message) {
  std::ostringstream text;

  for (uint8_t const part : SimulatorWebSocket::CalculateSha1(message)) {
    text << std::hex << std::setw(2) << std::setfill('0')
         << static_cast<uint16_t>(part);
  }
  return text.str();
}

inline std::string Base64(std::string const& text) {
  return SimulatorWebSocket::ConvertToBase64(text);
}

/* a text frame as a browser sends it: final, masked, and with a mask that is
 * not zeros, which would leave a decoder that unmasks wrongly undetected */
inline std::string ClientFrame(std::string const& payload) {
  std::array<uint8_t, 4> const mask{{0x12, 0x34, 0x56, 0x78}};
  std::string frame;

  frame += static_cast<char>(0x81);
  if (payload.size() < 126) {
    frame += static_cast<char>(SizeBits::Combine(kMasked, payload.size()));
  } else {
    frame += static_cast<char>(ByteBits::Combine(kMasked, 126u));
    frame += static_cast<char>(
        SizeBits::ReadBitGroup(payload.size(), kByte, kBitsPerByte));
    frame += static_cast<char>(SizeBits::ReadBitGroup(payload.size(), kByte));
  }
  frame.append(mask.begin(), mask.end());
  for (size_t i{0}; i < payload.size(); i++) {
    frame += static_cast<char>(
        ByteBits::ToggleBits(static_cast<uint8_t>(payload[i]), mask[i % 4]));
  }
  return frame;
}

/* an example of a standard: what goes in, and what has to come out */
struct Example {
  char const* name;
  char const* input;
  char const* output;
};

/* Decodes what `buffer` holds as far as a test needs it taken before the call
 * it tests; what it found is no part of the test. */
inline void TakeFrame(std::string& buffer) {
  max_matrix::Discard(SimulatorWebSocket::DecodeFrame(buffer));
}

#endif  // MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_HOST_SIMULATORWEBSOCKETFIXTURE_H_
