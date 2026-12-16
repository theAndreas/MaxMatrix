// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

// What the tests of SimulatorWebSocketTest.cpp share: the frames of a browser,
// and the examples of the standards.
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

// The bit of the second byte that says the frame is masked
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

// A text frame as a browser sends it: final, masked, and with a mask that is
// not zeros, which would leave a decoder that unmasks wrongly undetected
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

// An example of a standard: what goes in, and what has to come out
struct Example {
  char const* name;
  char const* input;
  char const* output;
};

// Decodes what `buffer` holds as far as a test needs it taken before the call
// it tests; what it found is no part of the test.
inline void TakeFrame(std::string& buffer) {
  max_matrix::Discard(SimulatorWebSocket::DecodeFrame(buffer));
}

// The examples of FIPS 180-2, appendix A, the last one two blocks long
constexpr std::array<Example, 3> kSha1Examples{{
    {"Empty", "", "da39a3ee5e6b4b0d3255bfef95601890afd80709"},
    {"OneBlock", "abc", "a9993e364706816aba3e25717850c26c9cd0d89d"},
    {"TwoBlocks", "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
     "84983e441c3bd26ebaae4aa1f95129e5e54670f1"},
}};

class Sha1Test : public ::testing::TestWithParam<Example> {};

// The examples of RFC 4648, section 10: every length of the last group
constexpr std::array<Example, 7> kBase64Examples{{
    {"Empty", "", ""},
    {"OneByte", "f", "Zg=="},
    {"TwoBytes", "fo", "Zm8="},
    {"ThreeBytes", "foo", "Zm9v"},
    {"FourBytes", "foob", "Zm9vYg=="},
    {"FiveBytes", "fooba", "Zm9vYmE="},
    {"SixBytes", "foobar", "Zm9vYmFy"},
}};

class Base64Test : public ::testing::TestWithParam<Example> {};

#endif  // MAXMATRIX_SIMULATOR_TEST_SUPPORT_FIXTURES_UNIT_HOST_SIMULATORWEBSOCKETFIXTURE_H_
