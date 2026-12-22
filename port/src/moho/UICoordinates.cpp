#include "UICoordinates.h"
#include "D3DDevice.h"

namespace Moho {
UICoordinates UICoordinates::ForHead(unsigned head) {
    return ForHead(CD3DDevice::Get(),head);
}
} // namespace Moho
