#pragma once

namespace Moho {
class Unit;

// Pending real and jammer contacts in CAiReconDBImpl::Update (12 bytes on x86).
struct ReconDetection {
    Unit* unit;
    bool fake;
    unsigned flags;
};
} // namespace Moho
