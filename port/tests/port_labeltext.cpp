#include "../src/moho/UILabelLines.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/ScriptState.h"
#include "labeltext_fixture.h"

namespace labeltext {
using namespace Moho;
ScriptState* vm;
struct Native {
    ui::LabelLines label;
    Case c;
    explicit Native(Case c):c(c) {
        LanguageSettings::Get().SetWhitespaceWrap(c.Whitespace());
        label.scrolling=c.Scrolling();
        label.elapsed=123.25f;
    }
    void Set(const std::string& text) {
        label.SetText(text,c.Localize()?vm->Get():nullptr,c.Truncate(),c.Width(),c.Wrap(),Measure);
        label.Update(c.Delta());
    }
    void Report() const {
        std::printf(" |%08x",floats::Bits(label.elapsed));
        Text(label.text);
        std::printf(" %u",unsigned(label.lines.size()));
        for (const auto& line:label.lines) Text(line);
    }
};
} // namespace labeltext
int main(int argc,char** argv) {
    Moho::ScriptState vm;
    labeltext::vm=&vm;
    labeltext::Check(!vm.Run(labeltext::localization,"@fixture"));
    // A single character wider than its box still makes progress.
    Moho::ui::LabelLines narrow;
    narrow.text=u8"A\u03a3";
    narrow.Layout(1,true,[](const char* s) { return *s?8.f:0.f; });
    labeltext::Check(narrow.lines==std::vector<std::string>({"A",u8"\u03a3"}));
    return labeltext::Run<labeltext::Native>(argc,argv);
}