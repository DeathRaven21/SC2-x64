#include "labellines_fixture.h"
#include "../src/moho/UILabelLines.h"

namespace labellines {
struct Native {
    Moho::ui::LabelLines label;
    void Add(const std::string& line) { label.lines.push_back(line); }
    int Width() { return label.Width([](const char* text) { return floats::FromBits(Measure(text)); }); }
    void Remove(U index) { label.Remove(index); }
    void Dump() const { for (auto& item:label.lines) Text(item); }
};
} // namespace labellines

int main(int argc,char** argv) { return labellines::Run<labellines::Native>(argc,argv); }