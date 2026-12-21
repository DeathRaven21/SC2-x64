#pragma once

namespace Moho {
class IAiCommandDispatch {
public:
    virtual ~IAiCommandDispatch()=default;                                     // 0x651c40, 0x651c50
    virtual void Wake()=0;
};

class IAiCommandILDispatch {
public:
    virtual ~IAiCommandILDispatch()=default;                                   // 0x651c70, 0x651c80
    virtual void Wake()=0;
    virtual void DetachAll()=0;
};
} // namespace Moho
