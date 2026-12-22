#pragma once
#include "gpg/Stream.h"
#include <cstdint>
#include <string>

namespace Moho::gsm_message {
struct Writer {
    gpg::Stream& stream;
    template<class T> bool operator()(const T& value) const {
        return stream.WriteBlock(reinterpret_cast<const char*>(&value),sizeof value);
    }
    bool operator()(const std::string& s) const {
        return s.size()<UINT32_MAX && stream.WriteBlock(s.c_str(),unsigned(s.size()+1));
    }
};
struct Reader {
    gpg::Stream& stream;
    template<class T> bool operator()(T& value) const {
        return stream.ReadBlock(reinterpret_cast<char*>(&value),sizeof value)==sizeof value;
    }
    bool operator()(bool& value) const {
        std::uint8_t byte;
        if (!stream.ReadUInt8(byte)) return false;
        value=byte!=0;
        return true;
    }
    bool operator()(std::string& s) const {
        s=stream.ReadCString();
        return true; // The mandatory fields after each string detect short packets.
    }
};
} // namespace Moho::gsm_message
