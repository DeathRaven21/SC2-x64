#include "neurallists_fixture.h"
#include "../src/moho/NeuralNetwork.h"
#include <stdexcept>

namespace neurallists {
struct Native {
    using Object=Moho::NeuralNetwork;
    std::vector<Object*> data;
    static void Setup() {
        std::vector<Object*> empty;
        bool length=false;
        try { empty.reserve(empty.max_size()+1); }
        catch (const std::length_error&) { length=true; }
        Check(length && empty.empty());
    }
    explicit Native(U capacity) { data.reserve(capacity); }
    U Size() const { return U(data.size()); }
    bool Is(U index,const Object* value) const { return data[index]==value; }
    void Insert(U index,U count,Object* item) {
        data.insert(data.begin()+index,count,item);
    }
    void Assign(const Native& source) { data=source.data; }
    void Transfer(const Native& source) { data.assign(source.data.begin(),source.data.end()); }
};
} // namespace neurallists
int main(int argc,char** argv) { return neurallists::Run<neurallists::Native>(argc,argv); }