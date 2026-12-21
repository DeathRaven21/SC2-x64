#pragma once
#include <cstdint>

namespace Moho {

struct WindowPoint { int x = -1, y = -1; };             // wxDefaultPosition, 0x14fe578
struct WindowRect { int x, y, width, height; };
struct WindowSize { int width = -1, height = -1; };    // wxDefaultSize, 0x14fe570

// Host boundary for the wxWindow construction at 0x42f8e0. The parent
// and child are platform window objects. The name is borrowed for this call.
struct WindowHost {
    virtual ~WindowHost() = default;
    virtual bool Create(WindowHost* parent, int id, WindowPoint position, WindowSize size,
                        std::int32_t style, const wchar_t* name) = 0;
};

} // namespace Moho
