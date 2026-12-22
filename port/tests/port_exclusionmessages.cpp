#include "exclusionmessages_fixture.h"
#include "../src/moho/ExclusionMessages.h"

namespace exclusionmessages {
using namespace Moho;
struct Native {
    ExclusionMessages lines;
    explicit Native(U) {}
    U Size() const { return U(lines.size()); }
    bool Add(const char* message) {
        gpg::ByteString line;
        line.Assign(message);
        auto [it,inserted]=AddExclusionMessage(lines,std::move(line));
        Check(!std::strcmp(it->Text(),message?message:""));
        return inserted;
    }
    void Dump() { for (const auto& line:lines) Item(line.Text()); }
    void EraseOne(U pos) {
        auto it=lines.erase(std::next(lines.begin(),pos));
        Next(it==lines.end()?nullptr:it->Text());
    }
    void Erase(U start,U stop) {
        auto it=lines.erase(std::next(lines.begin(),start),std::next(lines.begin(),stop));
        Next(it==lines.end()?nullptr:it->Text());
    }
};
} // namespace exclusionmessages
int main(int argc,char** argv) {
    auto result=exclusionmessages::Run<exclusionmessages::Native>(argc,argv);
    try {
        Moho::ui::CheckMapSize<4>(0x3ffffffe);
        exclusionmessages::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}
