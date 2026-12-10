// Changing the game's code in place: the patches of the loader and of the games (games/) write through these, which
// lift the page protection for the write, put it back and flush the instruction cache.
#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace codepatch {

bool is(uint32_t at, const void *bytes, size_t n);           // the code at `at` is these bytes
bool is(uint32_t at, std::initializer_list<uint8_t> bytes);
void put(uint32_t at, const void *bytes, size_t n);
void put_u32(uint32_t at, uint32_t v);
// a call (0xE8) or jmp (0xE9) at `at` to `to`, the rest of len (the instructions it replaces, 5 bytes or more) made nops
void branch(uint32_t at, uint8_t op, const void *to, uint32_t len = 5);
inline void branch(uint32_t at, uint8_t op, uint32_t to, uint32_t len = 5) { branch(at, op, (const void *)(uintptr_t)to, len); }
// the bytes of a call at `at` of `to` (to check a call site)
void call_bytes(uint32_t at, uint32_t to, uint8_t out[5]);
bool is_call(uint32_t at, uint32_t to);
// The first len bytes at `at` copied to executable memory of ours with a jmp to at + len after them: a hook that
// replaced them jumps there to go on as the game would. The caller has checked they are whole instructions that do
// not depend on where they are (no relative jump or call). Before the branch is written over them.
uint32_t moved_entry(uint32_t at, uint32_t len);

} // namespace codepatch
