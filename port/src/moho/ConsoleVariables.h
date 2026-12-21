#pragma once
#include "Console.h"

namespace Moho {

// The backing value is borrowed. A variable writes through to its owner,
// so changing the value from C++ is reflected by the next console query.
template<class T> class TConVar final : public CConCommand {
public:
    TConVar(Console& console,const char* name,const char* help,T& value)
        : CConCommand(console,name,help),mValue(value) {}
    void Execute(const ConsoleArgs&) override;
    static void ApplyArgs(const char* name,T& value,const ConsoleArgs&);
private:
    T& mValue;
};

struct TestConsoleVariables {
    explicit TestConsoleVariables(Console&);
    bool boolean=false;
    int integer=0;
    unsigned char byte=0;
    float number=0;
    std::string text="string";
private:
    TConVar<bool> mBoolean;
    TConVar<int> mInteger;
    TConVar<unsigned char> mByte;
    TConVar<float> mNumber;
    TConVar<std::string> mText;
};

} // namespace Moho
