// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/* Tests of the simulator's WebSocket protocol, against the RFCs rather than
 * against a browser.
 *
 * simulator/test/WebTest.sh talks to a running simulator over a real socket,
 * but only with short commands and one key. What a browser could send beyond
 * that - another key, a long message, a frame split across reads - is checked
 * here. */
#include "Host/SimulatorWebSocket.h"

#include <gtest/gtest.h>
#include <stdint.h>

#include <array>
#include <string>

#include "simulator/test/support/fixtures/unit/Host/SimulatorWebSocketFixture.h"
#include "test/support/CaseName.h"

namespace {

/* the examples of FIPS 180-2, appendix A, the last one two blocks long */
constexpr std::array<Example, 3> kSha1Examples{{
    {"Empty", "", "da39a3ee5e6b4b0d3255bfef95601890afd80709"},
    {"OneBlock", "abc", "a9993e364706816aba3e25717850c26c9cd0d89d"},
    {"TwoBlocks", "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
     "84983e441c3bd26ebaae4aa1f95129e5e54670f1"},
}};

class Sha1Test : public ::testing::TestWithParam<Example> {};

INSTANTIATE_TEST_SUITE_P(Fips180, Sha1Test, ::testing::ValuesIn(kSha1Examples),
                         CaseName<Example>);

// The hash is written as the standard prints it, in hex digits.
TEST_P(Sha1Test, MatchesTheStandardsExample) {
  std::string const hash{Sha1Hex(GetParam().input)};

  EXPECT_EQ(hash, GetParam().output);
}

/* the examples of RFC 4648, section 10: every length of the last group */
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

INSTANTIATE_TEST_SUITE_P(Rfc4648, Base64Test,
                         ::testing::ValuesIn(kBase64Examples),
                         CaseName<Example>);

// The padding says how many bytes the last group has.
TEST_P(Base64Test, MatchesTheRfcExample) {
  std::string const text{Base64(GetParam().input)};

  EXPECT_EQ(text, GetParam().output);
}

/* the example of RFC 6455, section 1.3, which names its answer */
TEST(SimulatorWebSocketTest, AcceptKeyMatchesTheRfcExample) {
  std::string const accept_key{
      SimulatorWebSocket::ConvertKeyToAcceptKey("dGhlIHNhbXBsZSBub25jZQ==")};

  EXPECT_EQ(accept_key, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
}

/* header names are case-insensitive, and a browser may put more than one space
 * after the colon */
TEST(SimulatorWebSocketTest, HandshakeFindsTheKeyInAnyCase) {
  SimulatorFoundText const found{SimulatorWebSocket::GetHandshakeAnswer(
      "GET /ws HTTP/1.1\r\nSEC-WEBSOCKET-KEY:   "
      "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")};

  std::string const& answer{found.text};
  ASSERT_TRUE(found.found);
  EXPECT_EQ(answer.compare(0, 13, "HTTP/1.1 101 "), 0);
  EXPECT_NE(
      answer.find("Sec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n"),
      std::string::npos);
  EXPECT_EQ(answer.substr(answer.size() - 4), "\r\n\r\n");
}

// A plain request to the path of the WebSocket, without the header that asks
// for one.
TEST(SimulatorWebSocketTest, HandshakeWithoutKeyFails) {
  SimulatorFoundText const found{SimulatorWebSocket::GetHandshakeAnswer(
      "GET /ws HTTP/1.1\r\nHost: localhost\r\n\r\n")};

  EXPECT_FALSE(found.found);
}

/* 125 bytes is the longest payload whose length fits in the second byte; a
 * panel update is about 400 */
TEST(SimulatorWebSocketTest, EncodeUsesTheShortLengthUpTo125Bytes) {
  std::string const frame{
      SimulatorWebSocket::EncodeFrame(std::string(125, 'x'))};

  ASSERT_EQ(frame.size(), 2u + 125u);
  EXPECT_EQ(static_cast<uint8_t>(frame[0]), 0x81);
  EXPECT_EQ(static_cast<uint8_t>(frame[1]), 125);
}

// A length whose two bytes differ, so that the two swapped would show.
TEST(SimulatorWebSocketTest, EncodeUsesThe16BitLengthFrom126Bytes) {
  std::string const frame{
      SimulatorWebSocket::EncodeFrame(std::string(300, 'x'))};

  ASSERT_EQ(frame.size(), 4u + 300u);
  EXPECT_EQ(static_cast<uint8_t>(frame[1]), 126);
  // 300 is 0x012C, the high byte first
  EXPECT_EQ(static_cast<uint8_t>(frame[2]), 0x01u);
  EXPECT_EQ(static_cast<uint8_t>(frame[3]), 0x2Cu);
  EXPECT_EQ(frame.substr(4), std::string(300, 'x'));
}

// One beyond the longest short length, the number that marks a long one.
TEST(SimulatorWebSocketTest, EncodeUsesThe16BitLengthAt126Bytes) {
  std::string const frame{
      SimulatorWebSocket::EncodeFrame(std::string(126, 'x'))};

  ASSERT_EQ(frame.size(), 4u + 126u);
  EXPECT_EQ(static_cast<uint8_t>(frame[1]), 126);
  EXPECT_EQ(static_cast<uint8_t>(frame[2]), 0x00u);
  EXPECT_EQ(static_cast<uint8_t>(frame[3]), 0x7Eu);
}

// The longest payload whose length fits in two bytes.
TEST(SimulatorWebSocketTest, EncodeUsesThe16BitLengthUpTo65535Bytes) {
  std::string const frame{
      SimulatorWebSocket::EncodeFrame(std::string(65535, 'x'))};

  ASSERT_EQ(frame.size(), 4u + 65535u);
  EXPECT_EQ(static_cast<uint8_t>(frame[1]), 126);
  EXPECT_EQ(static_cast<uint8_t>(frame[2]), 0xFFu);
  EXPECT_EQ(static_cast<uint8_t>(frame[3]), 0xFFu);
}

// A command of the page; the frame is taken from the buffer.
TEST(SimulatorWebSocketTest, DecodeUnmasksWhatABrowserSends) {
  std::string buffer{ClientFrame("wiring GENERIC")};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.opcode, kSimulatorWebSocketOpcodeText);
  EXPECT_EQ(frame.payload, "wiring GENERIC");
  EXPECT_TRUE(buffer.empty());
}

// A line longer than the 125 bytes of the short length.
TEST(SimulatorWebSocketTest, DecodeReadsThe16BitLength) {
  std::string const long_text(200, 'x');
  std::string buffer{ClientFrame(long_text)};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.payload, long_text);
}

/* A frame may arrive over several reads; until it is whole, nothing is taken
 * from the buffer. "hello" is a frame of 11 bytes: two of the header, four of
 * the mask and five of the text. */
TEST(SimulatorWebSocketTest, DecodeWaitsForTheMaskAfterTheHeader) {
  std::string buffer{ClientFrame("hello").substr(0, 2)};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(frame.complete);
  EXPECT_EQ(buffer.size(), 2u);
}

// One byte before the frame is whole.
TEST(SimulatorWebSocketTest, DecodeWaitsForTheLastByte) {
  std::string buffer{ClientFrame("hello").substr(0, 10)};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(frame.complete);
  EXPECT_EQ(buffer.size(), 10u);
}

// The first read brings all but the last byte.
TEST(SimulatorWebSocketTest, DecodeTakesAFrameALaterReadCompletes) {
  std::string const sent{ClientFrame("hello")};
  std::string buffer{sent.substr(0, 10)};
  TakeFrame(buffer);
  buffer += sent.substr(10);

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.payload, "hello");
}

/* The page sends "hello" and a command at once when it opens; both have to come
 * out, in order, one frame per call. */
TEST(SimulatorWebSocketTest, DecodeTakesTheFirstFrameFirst) {
  std::string buffer{ClientFrame("hello") + ClientFrame("upside-down 1")};

  SimulatorWebSocketFrame const first{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(first.complete);
  EXPECT_EQ(first.payload, "hello");
}

// Taking the first frame must leave the second whole.
TEST(SimulatorWebSocketTest, DecodeTakesTheSecondFrameNext) {
  std::string buffer{ClientFrame("hello") + ClientFrame("upside-down 1")};
  TakeFrame(buffer);

  SimulatorWebSocketFrame const second{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(second.complete);
  EXPECT_EQ(second.payload, "upside-down 1");
}

// A third call finds the buffer empty.
TEST(SimulatorWebSocketTest, DecodeOfTheTakenFramesLeavesNothing) {
  std::string buffer{ClientFrame("hello") + ClientFrame("upside-down 1")};
  TakeFrame(buffer);
  TakeFrame(buffer);

  SimulatorWebSocketFrame const none{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(none.complete);
}

// No command of the page is that long, so what has arrived is dropped.
TEST(SimulatorWebSocketTest, DecodeDropsA64BitLength) {
  std::string buffer{std::string("\x81\xFF", 2) + std::string(12, '\0')};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(frame.complete);
  EXPECT_TRUE(buffer.empty());
}

// Encoded without a mask, as only a browser masks.
TEST(SimulatorWebSocketTest, DecodeReadsWhatEncodeWrites) {
  std::string buffer{SimulatorWebSocket::EncodeFrame(std::string(300, 'y'))};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.opcode, kSimulatorWebSocketOpcodeText);
  EXPECT_EQ(frame.payload, std::string(300, 'y'));
}

}  // namespace
