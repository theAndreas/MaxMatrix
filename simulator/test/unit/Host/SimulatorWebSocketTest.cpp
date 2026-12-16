// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Tests of the simulator's WebSocket protocol, against the RFCs rather than
 * against a browser.
 *
 * simulator/test/WebTest.sh talks to a running simulator over a real socket,
 * but only with short commands and one key. What a browser could send beyond
 * that - another key, a long message, a frame split across reads - is checked
 * here.
 */
#include "Host/SimulatorWebSocket.h"

#include <gtest/gtest.h>
#include <stdint.h>

#include <array>
#include <string>

#include "simulator/test/support/fixtures/unit/Host/SimulatorWebSocketFixture.h"
#include "test/support/CaseName.h"

namespace {

// The examples of FIPS 180-2, appendix A, the last one two blocks long
constexpr std::array<Example, 3> kSha1Examples{{
    {"Empty", "", "da39a3ee5e6b4b0d3255bfef95601890afd80709"},
    {"OneBlock", "abc", "a9993e364706816aba3e25717850c26c9cd0d89d"},
    {"TwoBlocks", "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
     "84983e441c3bd26ebaae4aa1f95129e5e54670f1"},
}};

class Sha1Test : public ::testing::TestWithParam<Example> {};

INSTANTIATE_TEST_SUITE_P(Fips180, Sha1Test, ::testing::ValuesIn(kSha1Examples),
                         CaseName<Example>);

/*!
 * Test that the hash of each example of the standard is the one it prints, in
 * hex digits.
 */
TEST_P(Sha1Test, MatchesTheStandardsExample) {
  std::string const hash{Sha1Hex(GetParam().input)};

  EXPECT_EQ(hash, GetParam().output);
}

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

INSTANTIATE_TEST_SUITE_P(Rfc4648, Base64Test,
                         ::testing::ValuesIn(kBase64Examples),
                         CaseName<Example>);

/*!
 * Test that each example of the RFC is encoded as the RFC gives it, the padding
 * saying how many bytes the last group has.
 */
TEST_P(Base64Test, MatchesTheRfcExample) {
  std::string const text{Base64(GetParam().input)};

  EXPECT_EQ(text, GetParam().output);
}

/*!
 * Test that the key of the example of RFC 6455, section 1.3, gives the accept
 * key the RFC names as its answer.
 */
TEST(SimulatorWebSocketTest, AcceptKeyMatchesTheRfcExample) {
  std::string const accept_key{
      SimulatorWebSocket::ConvertKeyToAcceptKey("dGhlIHNhbXBsZSBub25jZQ==")};

  EXPECT_EQ(accept_key, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
}

/*!
 * Test that the handshake finds the key under a name in capitals and behind
 * three spaces, and answers 101 with the accept key and an empty line at the
 * end: header names are case-insensitive, and a browser may put more than one
 * space after the colon.
 */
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

/*!
 * Test that the handshake fails for a plain request to the path of the
 * WebSocket, without the header that asks for one.
 */
TEST(SimulatorWebSocketTest, HandshakeWithoutKeyFails) {
  SimulatorFoundText const found{SimulatorWebSocket::GetHandshakeAnswer(
      "GET /ws HTTP/1.1\r\nHost: localhost\r\n\r\n")};

  EXPECT_FALSE(found.found);
}

/*!
 * Test that a payload of 125 bytes, the longest whose length fits in the second
 * byte, goes in a text frame with the short length; a panel update is about
 * 400.
 */
TEST(SimulatorWebSocketTest, EncodeUsesTheShortLengthUpTo125Bytes) {
  std::string const frame{
      SimulatorWebSocket::EncodeFrame(std::string(125, 'x'))};

  ASSERT_EQ(frame.size(), 2u + 125u);
  EXPECT_EQ(static_cast<uint8_t>(frame[0]), 0x81);
  EXPECT_EQ(static_cast<uint8_t>(frame[1]), 125);
}

/*!
 * Test that a payload of 300 bytes gets the 16-bit length, the high byte first,
 * and follows it whole; 300 is a length whose two bytes differ, so that the two
 * swapped would show.
 */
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

/*!
 * Test that a payload of 126 bytes, one beyond the longest short length and the
 * number that marks a long one, gets the 16-bit length.
 */
TEST(SimulatorWebSocketTest, EncodeUsesThe16BitLengthAt126Bytes) {
  std::string const frame{
      SimulatorWebSocket::EncodeFrame(std::string(126, 'x'))};

  ASSERT_EQ(frame.size(), 4u + 126u);
  EXPECT_EQ(static_cast<uint8_t>(frame[1]), 126);
  EXPECT_EQ(static_cast<uint8_t>(frame[2]), 0x00u);
  EXPECT_EQ(static_cast<uint8_t>(frame[3]), 0x7Eu);
}

/*!
 * Test that a payload of 65535 bytes, the longest whose length fits in two
 * bytes, still gets the 16-bit length.
 */
TEST(SimulatorWebSocketTest, EncodeUsesThe16BitLengthUpTo65535Bytes) {
  std::string const frame{
      SimulatorWebSocket::EncodeFrame(std::string(65535, 'x'))};

  ASSERT_EQ(frame.size(), 4u + 65535u);
  EXPECT_EQ(static_cast<uint8_t>(frame[1]), 126);
  EXPECT_EQ(static_cast<uint8_t>(frame[2]), 0xFFu);
  EXPECT_EQ(static_cast<uint8_t>(frame[3]), 0xFFu);
}

/*!
 * Test that a masked text frame with a command of the page is unmasked, and the
 * frame taken from the buffer.
 */
TEST(SimulatorWebSocketTest, DecodeUnmasksWhatABrowserSends) {
  std::string buffer{ClientFrame("wiring GENERIC")};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.opcode, kSimulatorWebSocketOpcodeText);
  EXPECT_EQ(frame.payload, "wiring GENERIC");
  EXPECT_TRUE(buffer.empty());
}

/*!
 * Test that a line of 200 bytes, longer than the 125 of the short length, is
 * read whole by its 16-bit length.
 */
TEST(SimulatorWebSocketTest, DecodeReadsThe16BitLength) {
  std::string const long_text(200, 'x');
  std::string buffer{ClientFrame(long_text)};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.payload, long_text);
}

/*!
 * Test that the header of a frame alone is no frame yet and stays in the
 * buffer: a frame may arrive over several reads, and until it is whole, nothing
 * is taken from the buffer. "hello" is a frame of 11 bytes: two of the header,
 * four of the mask and five of the text.
 */
TEST(SimulatorWebSocketTest, DecodeWaitsForTheMaskAfterTheHeader) {
  std::string buffer{ClientFrame("hello").substr(0, 2)};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(frame.complete);
  EXPECT_EQ(buffer.size(), 2u);
}

/*!
 * Test that a frame one byte before it is whole is no frame yet and stays in
 * the buffer.
 */
TEST(SimulatorWebSocketTest, DecodeWaitsForTheLastByte) {
  std::string buffer{ClientFrame("hello").substr(0, 10)};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(frame.complete);
  EXPECT_EQ(buffer.size(), 10u);
}

/*!
 * Test that a frame a later read completes is decoded whole.
 *
 * - Read all but the last byte, and decode once.
 * - Read the last byte, and expect the frame decoded.
 */
TEST(SimulatorWebSocketTest, DecodeTakesAFrameALaterReadCompletes) {
  std::string const sent{ClientFrame("hello")};
  std::string buffer{sent.substr(0, 10)};
  TakeFrame(buffer);
  buffer += sent.substr(10);

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.payload, "hello");
}

/*!
 * Test that of two frames that arrived together the first comes out first: the
 * page sends "hello" and a command at once when it opens, and both have to come
 * out, in order, one frame per call.
 */
TEST(SimulatorWebSocketTest, DecodeTakesTheFirstFrameFirst) {
  std::string buffer{ClientFrame("hello") + ClientFrame("upside-down 1")};

  SimulatorWebSocketFrame const first{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(first.complete);
  EXPECT_EQ(first.payload, "hello");
}

/*!
 * Test that the second of two frames that arrived together comes out next, as
 * taking the first must leave the second whole.
 */
TEST(SimulatorWebSocketTest, DecodeTakesTheSecondFrameNext) {
  std::string buffer{ClientFrame("hello") + ClientFrame("upside-down 1")};
  TakeFrame(buffer);

  SimulatorWebSocketFrame const second{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(second.complete);
  EXPECT_EQ(second.payload, "upside-down 1");
}

/*!
 * Test that a third call, once both frames are taken, finds the buffer empty
 * and gives no frame.
 */
TEST(SimulatorWebSocketTest, DecodeOfTheTakenFramesLeavesNothing) {
  std::string buffer{ClientFrame("hello") + ClientFrame("upside-down 1")};
  TakeFrame(buffer);
  TakeFrame(buffer);

  SimulatorWebSocketFrame const none{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(none.complete);
}

/*!
 * Test that a frame with the 64-bit length is no frame, and what has arrived is
 * dropped, as no command of the page is that long.
 */
TEST(SimulatorWebSocketTest, DecodeDropsA64BitLength) {
  std::string buffer{std::string("\x81\xFF", 2) + std::string(12, '\0')};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  EXPECT_FALSE(frame.complete);
  EXPECT_TRUE(buffer.empty());
}

/*!
 * Test that what EncodeFrame() writes, without a mask as only a browser masks,
 * is decoded to its text.
 */
TEST(SimulatorWebSocketTest, DecodeReadsWhatEncodeWrites) {
  std::string buffer{SimulatorWebSocket::EncodeFrame(std::string(300, 'y'))};

  SimulatorWebSocketFrame const frame{SimulatorWebSocket::DecodeFrame(buffer)};

  ASSERT_TRUE(frame.complete);
  EXPECT_EQ(frame.opcode, kSimulatorWebSocketOpcodeText);
  EXPECT_EQ(frame.payload, std::string(300, 'y'));
}

}  // namespace
