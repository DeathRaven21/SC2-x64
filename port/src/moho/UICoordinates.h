#pragma once
#include "DrawMath.h"

namespace Moho {
struct UICoordinates {
    unsigned width,height;
    static UICoordinates ForHead(unsigned);
    template<class Device> static UICoordinates ForHead(Device& device,unsigned head) {
        return {device.Width(head),device.Height(head)};
    }

    // The width was stored in a float temporary. Height stayed in the
    // x87 register through multiplication or division, including zero.
    draw::Point2 ToPixels(draw::Point2 point) const {                           // 0xa4c200
        return {point.x*float(width),float(static_cast<long double>(point.y)*height)};
    }
    draw::Point2 FromPixels(draw::Point2 point) const {                         // 0xa4c270
        return {point.x/float(width),float(static_cast<long double>(point.y)/height)};
    }
};

inline draw::Point2 DivideUI(draw::Point2 point,draw::Point2 size) {           // 0xa4c2e0
    return {point.x/size.x,point.y/size.y};
}
} // namespace Moho
