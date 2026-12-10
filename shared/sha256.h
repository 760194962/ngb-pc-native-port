// SHA-256 as lower-case hex (Windows CNG), for the loader and the launcher: the known builds are told by it
// (known_xbes.inc). "" when it cannot be computed (never one of the known hashes).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

std::string sha256_hex(const void *data, size_t size);
inline std::string sha256_hex(const std::vector<uint8_t> &data) { return sha256_hex(data.data(), data.size()); }
std::string sha256_file(const std::wstring &path); // read in 1 MB pieces; "" when it cannot be read
