#include "../include/Security.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr std::array<std::uint32_t, 64> kSha256Constants = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu,
    0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u,
    0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u,
    0xc19bf174u, 0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau, 0x983e5152u,
    0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
    0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu,
    0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u,
    0xd6990624u, 0xf40e3585u, 0x106aa070u, 0x19a4c116u, 0x1e376c08u,
    0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu,
    0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

std::uint32_t rotr(std::uint32_t value, unsigned int bits) {
  return (value >> bits) | (value << (32u - bits));
}

// RFC 6234 SHA-256
std::array<std::uint8_t, 32> sha256(const std::vector<std::uint8_t> &input) {
  std::uint32_t h0 = 0x6a09e667u;
  std::uint32_t h1 = 0xbb67ae85u;
  std::uint32_t h2 = 0x3c6ef372u;
  std::uint32_t h3 = 0xa54ff53au;
  std::uint32_t h4 = 0x510e527fu;
  std::uint32_t h5 = 0x9b05688cu;
  std::uint32_t h6 = 0x1f83d9abu;
  std::uint32_t h7 = 0x5be0cd19u;

  std::vector<std::uint8_t> data = input;
  const std::uint64_t bitLen = static_cast<std::uint64_t>(data.size()) * 8u;

  data.push_back(0x80u);
  while ((data.size() % 64u) != 56u) {
    data.push_back(0x00u);
  }
  for (int i = 7; i >= 0; --i) {
    data.push_back(static_cast<std::uint8_t>((bitLen >> (i * 8)) & 0xffu));
  }

  std::array<std::uint32_t, 64> w{};
  for (std::size_t chunk = 0; chunk < data.size(); chunk += 64u) {
    for (std::size_t i = 0; i < 16u; ++i) {
      w[i] = (static_cast<std::uint32_t>(data[chunk + i * 4u]) << 24) |
             (static_cast<std::uint32_t>(data[chunk + i * 4u + 1u]) << 16) |
             (static_cast<std::uint32_t>(data[chunk + i * 4u + 2u]) << 8) |
             static_cast<std::uint32_t>(data[chunk + i * 4u + 3u]);
    }
    for (std::size_t i = 16u; i < 64u; ++i) {
      const std::uint32_t s0 =
          rotr(w[i - 15u], 7u) ^ rotr(w[i - 15u], 18u) ^ (w[i - 15u] >> 3);
      const std::uint32_t s1 =
          rotr(w[i - 2u], 17u) ^ rotr(w[i - 2u], 19u) ^ (w[i - 2u] >> 10);
      w[i] = w[i - 16u] + s0 + w[i - 7u] + s1;
    }

    std::uint32_t a = h0;
    std::uint32_t b = h1;
    std::uint32_t c = h2;
    std::uint32_t d = h3;
    std::uint32_t e = h4;
    std::uint32_t f = h5;
    std::uint32_t g = h6;
    std::uint32_t h = h7;

    for (std::size_t i = 0; i < 64u; ++i) {
      const std::uint32_t s1 = rotr(e, 6u) ^ rotr(e, 11u) ^ rotr(e, 25u);
      const std::uint32_t ch = (e & f) ^ ((~e) & g);
      const std::uint32_t temp1 = h + s1 + ch + kSha256Constants[i] + w[i];
      const std::uint32_t s0 = rotr(a, 2u) ^ rotr(a, 13u) ^ rotr(a, 22u);
      const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      const std::uint32_t temp2 = s0 + maj;

      h = g;
      g = f;
      f = e;
      e = d + temp1;
      d = c;
      c = b;
      b = a;
      a = temp1 + temp2;
    }

    h0 += a;
    h1 += b;
    h2 += c;
    h3 += d;
    h4 += e;
    h5 += f;
    h6 += g;
    h7 += h;
  }

  std::array<std::uint8_t, 32> digest{};
  const std::array<std::uint32_t, 8> state = {h0, h1, h2, h3, h4, h5, h6, h7};
  for (std::size_t i = 0; i < 8u; ++i) {
    digest[i * 4u] = static_cast<std::uint8_t>((state[i] >> 24) & 0xffu);
    digest[i * 4u + 1u] = static_cast<std::uint8_t>((state[i] >> 16) & 0xffu);
    digest[i * 4u + 2u] = static_cast<std::uint8_t>((state[i] >> 8) & 0xffu);
    digest[i * 4u + 3u] = static_cast<std::uint8_t>(state[i] & 0xffu);
  }
  return digest;
}

// RFC 2104 HMAC-SHA256
std::array<std::uint8_t, 32>
hmacSha256(const std::vector<std::uint8_t> &key,
           const std::vector<std::uint8_t> &message) {
  constexpr std::size_t blockSize = 64u;
  std::vector<std::uint8_t> keyBlock(blockSize, 0x00u);

  if (key.size() > blockSize) {
    const auto hashed = sha256(key);
    for (std::size_t i = 0; i < hashed.size(); ++i) {
      keyBlock[i] = hashed[i];
    }
  } else {
    for (std::size_t i = 0; i < key.size(); ++i) {
      keyBlock[i] = key[i];
    }
  }

  std::vector<std::uint8_t> inner;
  inner.reserve(blockSize + message.size());
  for (std::size_t i = 0; i < blockSize; ++i) {
    inner.push_back(static_cast<std::uint8_t>(keyBlock[i] ^ 0x36u));
  }
  inner.insert(inner.end(), message.begin(), message.end());
  const auto innerDigest = sha256(inner);

  std::vector<std::uint8_t> outer;
  outer.reserve(blockSize + innerDigest.size());
  for (std::size_t i = 0; i < blockSize; ++i) {
    outer.push_back(static_cast<std::uint8_t>(keyBlock[i] ^ 0x5cu));
  }
  outer.insert(outer.end(), innerDigest.begin(), innerDigest.end());
  return sha256(outer);
}

std::string toHex(const std::vector<std::uint8_t> &bytes) {
  static constexpr char hexChars[] = "0123456789abcdef";
  std::string out;
  out.reserve(bytes.size() * 2u);
  for (std::uint8_t b : bytes) {
    out.push_back(hexChars[(b >> 4) & 0x0fu]);
    out.push_back(hexChars[b & 0x0fu]);
  }
  return out;
}

int hexNibble(char ch) {
  if (ch >= '0' && ch <= '9') {
    return ch - '0';
  }
  if (ch >= 'a' && ch <= 'f') {
    return 10 + (ch - 'a');
  }
  if (ch >= 'A' && ch <= 'F') {
    return 10 + (ch - 'A');
  }
  return -1;
}

std::vector<std::uint8_t> fromHex(const std::string &hex) {
  if (hex.empty() || (hex.size() % 2u) != 0u) {
    throw std::invalid_argument("Invalid hex string");
  }
  std::vector<std::uint8_t> bytes;
  bytes.reserve(hex.size() / 2u);
  for (std::size_t i = 0; i < hex.size(); i += 2u) {
    const int hi = hexNibble(hex[i]);
    const int lo = hexNibble(hex[i + 1u]);
    if (hi < 0 || lo < 0) {
      throw std::invalid_argument("Invalid hex character");
    }
    bytes.push_back(static_cast<std::uint8_t>((hi << 4) | lo));
  }
  return bytes;
}

} // namespace

namespace Security {

bool isValidPinFormat(const std::string &pin) {
  if (pin.size() < 4u || pin.size() > 6u) {
    return false;
  }
  for (char ch : pin) {
    if (ch < '0' || ch > '9') {
      return false;
    }
  }
  return true;
}

std::string generateSaltHex(std::size_t numBytes) {
  if (numBytes == 0u) {
    throw std::invalid_argument("Salt length must be positive");
  }

  std::vector<std::uint8_t> salt(numBytes);
  std::ifstream urandom("/dev/urandom", std::ios::binary);
  if (urandom.is_open()) {
    urandom.read(reinterpret_cast<char *>(salt.data()),
                 static_cast<std::streamsize>(numBytes));
    if (urandom.gcount() == static_cast<std::streamsize>(numBytes)) {
      return toHex(salt);
    }
  }

  std::random_device rd;
  for (std::uint8_t &byte : salt) {
    byte = static_cast<std::uint8_t>(rd() & 0xffu);
  }
  return toHex(salt);
}

// RFC 2898 PBKDF2-HMAC-SHA256 (32-byte derived key)
std::string hashPin(const std::string &pin, const std::string &saltHex,
                    std::uint32_t iterations) {
  if (iterations == 0u) {
    throw std::invalid_argument("PBKDF2 iterations must be positive");
  }

  const std::vector<std::uint8_t> password(pin.begin(), pin.end());
  const std::vector<std::uint8_t> salt = fromHex(saltHex);

  std::vector<std::uint8_t> saltWithIndex = salt;
  saltWithIndex.push_back(0x00u);
  saltWithIndex.push_back(0x00u);
  saltWithIndex.push_back(0x00u);
  saltWithIndex.push_back(0x01u);

  auto u = hmacSha256(password, saltWithIndex);
  auto t = u;

  for (std::uint32_t i = 1u; i < iterations; ++i) {
    std::vector<std::uint8_t> uVec(u.begin(), u.end());
    u = hmacSha256(password, uVec);
    for (std::size_t j = 0; j < t.size(); ++j) {
      t[j] = static_cast<std::uint8_t>(t[j] ^ u[j]);
    }
  }

  return toHex(std::vector<std::uint8_t>(t.begin(), t.end()));
}

bool constantTimeEquals(const std::string &a, const std::string &b) {
  if (a.size() != b.size()) {
    return false;
  }
  unsigned int diff = 0u;
  for (std::size_t i = 0; i < a.size(); ++i) {
    diff |= static_cast<unsigned char>(a[i]) ^
            static_cast<unsigned char>(b[i]);
  }
  return diff == 0u;
}

bool verifyPin(const std::string &pin, const std::string &saltHex,
               const std::string &expectedHashHex, std::uint32_t iterations) {
  if (saltHex.empty() || expectedHashHex.empty()) {
    return false;
  }
  try {
    const std::string derived = hashPin(pin, saltHex, iterations);
    return constantTimeEquals(derived, expectedHashHex);
  } catch (const std::invalid_argument &) {
    return false;
  }
}

} // namespace Security
