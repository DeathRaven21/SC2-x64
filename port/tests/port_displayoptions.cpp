#include "CommandLine.h"
#include "DisplayOptions.h"
#include "displayoptions_fixture.h"

namespace displayopts {
using namespace Moho;
struct Native {
    template<class List> static void Print(const List& values) {
        for (auto& name:values) Alias(name.c_str());
        std::putchar('\n');
    }
    Native() {
        const auto& names=DisplayAliases::Get();
        Print(names.prefix);Print(names.adapter);Print(names.maximize);Print(names.dual);
        Print(names.head);Print(names.fullscreen);Print(names.windowed);Print(names.safe);
    }
    void Query(int argc,const char* const* argv) {
        CommandLine command(argc,argv);
        DisplayOptions options(command);
        Flags(options.Maximize(),options.SafeMode());
        DisplayOptions::Values values{"previous launch setting"};
        for (auto handler:{&DisplayOptions::Adapter,&DisplayOptions::DualHead,
                           &DisplayOptions::Fullscreen,&DisplayOptions::Windowed}) {
            Result((options.*handler)(values));
            for (auto& value:values) Element(value.c_str());
        }
    }
};
} // namespace displayopts

int main(int argc,char** argv) { return displayopts::Run<displayopts::Native>(argc,argv); }
