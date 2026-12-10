// SHA-256 as lower-case hex (sha256.h).
#include "sha256.h"

#include <windows.h>

#include <bcrypt.h>

#include <cstdio>

namespace {

// A running hash: open, feed, finish (each step may fail; then "")
struct Hash {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    bool ok;
    Hash()
    {
        ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0 &&
             BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) == 0;
    }
    ~Hash()
    {
        if (h) BCryptDestroyHash(h);
        if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    }
    void add(const void *p, size_t n)
    {
        const uint8_t *b = (const uint8_t *)p;
        while (ok && n) { // ULONG pieces
            ULONG k = n > 0x40000000 ? 0x40000000 : (ULONG)n;
            ok = BCryptHashData(h, (PUCHAR)b, k, 0) == 0;
            b += k, n -= k;
        }
    }
    std::string hex()
    {
        uint8_t d[32];
        if (!ok || BCryptFinishHash(h, d, 32, 0) != 0) return "";
        char s[65];
        for (int i = 0; i < 32; i++) snprintf(s + i * 2, 3, "%02x", d[i]);
        return s;
    }
};

} // namespace

std::string sha256_hex(const void *data, size_t size)
{
    Hash hash;
    hash.add(data, size);
    return hash.hex();
}

std::string sha256_file(const std::wstring &path)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return "";
    Hash hash;
    std::vector<uint8_t> buf(1 << 20);
    DWORD got = 0;
    bool read_ok = true;
    while ((read_ok = ReadFile(f, buf.data(), (DWORD)buf.size(), &got, nullptr) != 0) && got) hash.add(buf.data(), got);
    CloseHandle(f);
    return read_ok ? hash.hex() : "";
}
