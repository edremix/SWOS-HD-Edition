#pragma once
#include <rex/runtime.h>
#include <rex/memory.h>
#include <rex/ppc.h>
#include <fstream>
#include <map>
#include <vector>
#include <cstring>

inline std::map<uint32_t, uint32_t> swos_relocated_addresses;
inline rex::memory::Memory* swos_guest_memory = nullptr;
inline uint32_t swos_mod_blob_begin=0,swos_mod_blob_size=0;
void SwosRelocatePointer(PPCRegister& value);
void SwosSafeNumberSprite(PPCRegister& value);
void SwosNaturalSkinPalette();
void SwosAspectMatrix(PPCRegister& name, PPCRegister& matrix);
void SwosAspectMatrixA(PPCRegister& name, PPCRegister& matrix);
void SwosAspectMatrixB(PPCRegister& name, PPCRegister& matrix);
void SwosAspectMatrixC(PPCRegister& name, PPCRegister& matrix);
void SwosCameraProbe(PPCRegister& camera);

// Data-only patch file. Every original byte is checked before any guest data
// is changed. Relocations point into one process-lifetime guest allocation.
inline void SwosLoadDataMod(rex::Runtime& runtime, const std::filesystem::path& file) {
  std::ifstream input(file, std::ios::binary | std::ios::ate);
  if (!input) throw std::runtime_error("SWOS mod patch file missing");
  const auto length = input.tellg();
  if (length < 20 || length > 32 * 1024 * 1024) throw std::runtime_error("Invalid SWOS mod file size");
  std::vector<uint8_t> data(static_cast<size_t>(length));
  input.seekg(0); input.read(reinterpret_cast<char*>(data.data()), data.size());
  if (!input || std::memcmp(data.data(), "SWM1", 4)) throw std::runtime_error("Invalid SWOS mod header");
  size_t cursor = 4;
  auto read_u32 = [&]() {
    if (cursor + 4 > data.size()) throw std::runtime_error("Truncated SWOS mod");
    const uint32_t v = uint32_t(data[cursor]) | uint32_t(data[cursor + 1]) << 8 |
        uint32_t(data[cursor + 2]) << 16 | uint32_t(data[cursor + 3]) << 24;
    cursor += 4; return v;
  };
  auto take = [&](uint32_t n) {
    if (n > data.size() - cursor) throw std::runtime_error("SWOS mod range overflow");
    const auto* p = data.data() + cursor; cursor += n; return p;
  };
  const uint32_t blob_size = read_u32(), reloc_count = read_u32();
  const uint32_t patch_count = read_u32(), pointer_count = read_u32();
  if (!blob_size || blob_size > 8 * 1024 * 1024 || reloc_count > 100000 || patch_count > 100000 || pointer_count > 100000)
    throw std::runtime_error("SWOS mod limits exceeded");
  const auto* blob = take(blob_size);
  std::vector<std::pair<uint32_t, uint32_t>> relocations;
  for (uint32_t i = 0; i < reloc_count; ++i) {
    const uint32_t at = read_u32(), target = read_u32();
    if (at > blob_size - 4 || target >= blob_size) throw std::runtime_error("Invalid SWOS mod relocation");
    relocations.emplace_back(at, target);
  }
  struct Patch { uint32_t address, size; const uint8_t* expected; const uint8_t* replacement; };
  std::vector<Patch> patches;
  auto* memory = runtime.memory();
  swos_guest_memory = memory;
  auto validate_address = [](uint32_t at, uint32_t size) {
    if (at < 0x82490000 || at > 0x826E4B4C || size > 0x826E4B4C - at)
      throw std::runtime_error("SWOS patch outside supported image data");
  };
  for (uint32_t i = 0; i < patch_count; ++i) {
    const uint32_t address = read_u32(), size = read_u32();
    validate_address(address, size);
    const auto* expected = take(size); const auto* replacement = take(size);
    if (std::memcmp(memory->TranslateVirtual(address), expected, size)) throw std::runtime_error("SWOS mod original-data mismatch");
    patches.push_back({address, size, expected, replacement});
  }
  struct Pointer { uint32_t address, original, offset; };
  std::vector<Pointer> pointers;
  for (uint32_t i = 0; i < pointer_count; ++i) {
    const uint32_t address = read_u32(), original = read_u32(), offset = read_u32();
    if (offset >= blob_size) throw std::runtime_error("SWOS pointer target overflow");
    if (address) {
      validate_address(address, 4);
      const auto* p = memory->TranslateVirtual<const uint8_t*>(address);
      const uint32_t current = uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
      if (current != original) throw std::runtime_error("SWOS mod pointer mismatch");
    }
    pointers.push_back({address, original, offset});
  }
  if (cursor != data.size()) throw std::runtime_error("Unexpected trailing SWOS mod data");
  const uint32_t allocation = memory->SystemHeapAlloc(blob_size);
  if (!allocation) throw std::runtime_error("SWOS mod allocation failed");
  swos_mod_blob_begin=allocation;swos_mod_blob_size=blob_size;
  auto* destination = memory->TranslateVirtual<uint8_t*>(allocation);
  std::memcpy(destination, blob, blob_size);
  auto store_be = [](uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v); };
  for (const auto& [at, target] : relocations) store_be(destination + at, allocation + target);
  for (const auto& p : patches) std::memcpy(memory->TranslateVirtual(p.address), p.replacement, p.size);
  swos_relocated_addresses.clear();
  for (const auto& p : pointers) {
    if (p.original) swos_relocated_addresses[p.original] = allocation + p.offset;
    if (p.address) store_be(memory->TranslateVirtual<uint8_t*>(p.address), allocation + p.offset);
  }
  REXLOG_INFO("SWOS data mod loaded: {} patches, {} pointers, {} relocated bytes", patch_count, pointer_count, blob_size);
}
