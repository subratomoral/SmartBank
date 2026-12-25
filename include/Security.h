#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace Security {

constexpr std::size_t kDefaultSaltBytes = 16;
constexpr std::uint32_t kDefaultPbkdf2Iterations = 20000;
constexpr int kMaxFailedPinAttempts = 3;

bool isValidPinFormat(const std::string &pin);

std::string generateSaltHex(std::size_t numBytes = kDefaultSaltBytes);

std::string hashPin(const std::string &pin, const std::string &saltHex,
                    std::uint32_t iterations = kDefaultPbkdf2Iterations);

bool verifyPin(const std::string &pin, const std::string &saltHex,
               const std::string &expectedHashHex,
               std::uint32_t iterations = kDefaultPbkdf2Iterations);

bool constantTimeEquals(const std::string &a, const std::string &b);

} // namespace Security
