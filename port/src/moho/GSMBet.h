#pragma once

namespace Moho {
// The frame and session share one four-word challenge record.
struct GSMBet {
    int state=0;
    unsigned source=0xff,rounds=1,target=0xff;
};
} // namespace Moho
