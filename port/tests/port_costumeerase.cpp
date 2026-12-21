#include "costumeerase_fixture.h"
#include "../src/moho/UnitCostumes.h"
#include <iterator>

namespace costumeerase {
struct Native {
    decltype(Moho::UnitCostumes::mCategories) values;
    explicit Native(U) {}
    U Size() const { return U(values.size()); }
    void Add(const std::string& s) { std::putchar(values.insert(s).second?'+':'-'); }
    void Erase(U first,U last) {
        auto result=values.erase(std::next(values.begin(),first),std::next(values.begin(),last));
        if (result==values.end()) std::putchar('.');
        else Show(*result);
    }
    void Dump() const {
        std::putchar('[');
        for (auto& s:values) Show(s);
        std::putchar(']');
    }
};
} // namespace costumeerase
int main(int argc,char** argv) { return costumeerase::Run<costumeerase::Native>(argc,argv); }
