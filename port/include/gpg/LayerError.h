#pragma once
#include <exception>
#include <string>

namespace gpg {

// Both layers store source file, line and message in this order. The types
// remain distinct so an input error never matches a graphics error handler.
template<class Layer>
class LayerError : public std::exception {
    std::string file_;
    int line_;
    std::string message_;
public:
    LayerError() : file_("<unknown>"), line_(0), message_("<undefined>") {} // 0xb95010, 0xb99090
    LayerError(const std::string& file, int line, const std::string& message) // 0xb950a0, 0xb99140
        : file_(file), line_(line), message_(message) {}
    LayerError(const LayerError&) = default;             // 0xb93950
    LayerError& operator=(const LayerError&) = default;  // 0xb939e0
    ~LayerError() override = default;                    // 0xb95130, 0xb991d0
    const char* whatFile() const noexcept { return file_.c_str(); } // 0xb95190, 0xb99230
    int whatLine() const noexcept { return line_; }                 // 0xb951a0, 0xb99240
    const char* what() const noexcept override { return message_.c_str(); } // 0xb951b0, 0xb99250
};

namespace ial {
struct Class {
    Class() = default;                         // 0xb95260
    Class(const Class&) = default;             // 0xb951c0
    Class& operator=(const Class&) = default;  // 0xb951d0
    virtual ~Class() = default;                // 0xb95270
};
using Error = LayerError<Class>;
}
namespace gal {
struct Class {
    Class() = default;                         // 0xb9a0c0
    virtual ~Class() = default;                // 0xb9a0f0
};
using Error = LayerError<Class>;
}

} // namespace gpg
