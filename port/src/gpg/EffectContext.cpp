#include "gpg/EffectContext.h"

namespace gpg::gal {

// 0xb97e80. The file variant carries no source buffer.
EffectContext::EffectContext(uint8_t option, const char* label, const char* path,
                             const Macros& definitions, EffectPool* sharedPool)
    : source(1), flag(option), name(label), compiledPath(path),
      pool(sharedPool), macros(definitions) {}

// 0xb97f50. Copy the exact view, including any offset from the allocation.
EffectContext::EffectContext(uint8_t option, const char* label, const char* path,
                             const MemBuffer<const char>& data,
                             const Macros& definitions, EffectPool* sharedPool)
    : source(2), flag(option), name(label), compiledPath(path), bytes(data),
      pool(sharedPool), macros(definitions) {}

// 0xb98100. Snapshot both C strings before growing the vector. The caller
// may refer to an existing entry. Duplicate keys stay in insertion order.
void EffectContext::AddMacro(const char* key, const char* value) {
    macros.push_back(EffectMacro(key,value));
}

} // namespace gpg::gal
