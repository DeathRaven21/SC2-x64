#include "customaicategory_fixture.h"
#include "../src/moho/CustomAICategory.h"

namespace customaicategory {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    AIOptionBase items[20]{};
    Categories categories;
    OptionCategory current;
    explicit Native(U) {}
    AIOptionBase* Get(U v) { return v?items+v-1:nullptr; }
    void Start(const std::string& label,U id) {
        current.name=label;
        current.controls=reinterpret_cast<CategoryControls*>(std::uintptr_t(id));
        OptionList{}.swap(current.options);
    }
    void Push(U at,U id) {
        if (at==current.options.size()) AddOption(current.options,Get(id));
        else InsertOption(current.options,at,Get(id));
        Show(U(current.options.capacity()));
    }
    void Edit(U row,U id) { AddOption(categories[row].options,Get(id)); }
    void Clone(U at,U from) { InsertCategory(categories,at,categories[from]); }
    void Add(U at) {
        if (at==categories.size()) AddCategory(categories,current);
        else InsertCategory(categories,at,current);
    }
    void Assign(U to,U from) { categories[to]=categories[from]; }
    void Erase(U a,U b) {
        auto next=categories.erase(categories.begin()+a,categories.begin()+b);
        Show(U(next-categories.begin()));
    }
    void Trace() const {
        Size(U(categories.size()),U(categories.capacity()));
        for (auto& row:categories) {
            Text(row.name);
            Show(U(reinterpret_cast<std::uintptr_t>(row.controls)));
            Size(U(row.options.size()),U(row.options.capacity()));
            for (auto* p:row.options) Show(p?1+U(p-items):0);
        }
    }
    static void Limits() {
        try { SimVectorAppendCapacity<4>(0x3fffffff);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
        try { SimVectorAppendCapacity<48>(0x5555555);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
    }
};
} // namespace customaicategory

int main(int argc,char** argv) { return customaicategory::Run<customaicategory::Native>(argc,argv); }