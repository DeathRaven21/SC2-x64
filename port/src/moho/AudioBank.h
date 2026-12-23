#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace Moho::audio {

// PC event projects refer to waves by zero-based bank index. Display names
// are truncated to 30 bytes on disk and need not be unique, especially in VO.
struct BankSample {
    std::string name;
    uint64_t offset=0;
    uint32_t frames=0,storedBytes=0;
    uint32_t loopFirst=0,loopLast=0; // Inclusive endpoints. Events enable looping.
    uint32_t mode=0,rate=0;
    uint16_t volume=0,priority=0,channels=0;
    int16_t pan=0;
};

class AudioBank {
public:
    // Reads the directory of a plain PC FSB4 bank. PCM stays on disk. Failure
    // leaves a previously opened bank intact.
    bool Open(const std::filesystem::path& path);
    const std::vector<BankSample>& Samples() const { return mSamples; }

    // Interleaved signed PCM16, in frames, for the mixer thread. The caller
    // supplies space for count * channels values. Never return bank padding.
    bool Read(size_t wave,uint32_t first,uint32_t count,int16_t* out);

private:
    std::ifstream mStream;
    std::vector<BankSample> mSamples;
};

} // namespace Moho::audio
