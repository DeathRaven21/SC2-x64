#pragma once

namespace Moho {
class IClientManager;
struct SimStepTiming;
struct TimeBarRenderer;

// Values read under the driver's command lock. The client table measures
// each string before placing its right-aligned numeric columns.
struct DriverOverlay {
    const SimStepTiming& timing;
    unsigned next,issued,queued;
    void DrawTiming(TimeBarRenderer&) const;
    void DrawClients(TimeBarRenderer&,IClientManager&,float x,float y,
                     float anchorX,float anchorY) const;
};
} // namespace Moho
