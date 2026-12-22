#include "customaiowners_fixture.h"
#include "../src/moho/CustomAIOption.h"
#include <iterator>

namespace customaiowners {
using namespace Moho;
using namespace Moho::UICustomAI;
using Strings=std::map<ECustomAIDiff,std::string>;
struct Native {
    Trial t;
    AIOption<OptionRanges> range;
    AIOption<OptionSelection> selection;
    AIOption<float> number;
    AIOption<std::string> string;
    EditDefaults edit;
    Strings& data;
    OptionControls* control=nullptr;
    explicit Native(Trial trial) : t(trial),data(t.Kind()==3?string.defaults:edit.strings) {
        if (t.HasControls()) control=reinterpret_cast<OptionControls*>(&edit);
        Setup(range);Setup(selection);Setup(number);Setup(string);
        range.value.SetBounds(floats::FromBits(t.Number()),1.f);
        range.value.SetDefault(ECAID_Easy,floats::FromBits(t.Number()));
        selection.value.AddName(t.Value(0));
        selection.value.Select(t.Value(0));
        number.value=floats::FromBits(t.Number());
        number.defaults[ECAID_Easy]=number.value;
        string.Set(t.Value(4));
    }
    template<class T> void Setup(AIOption<T>& option) {
        Check(option.reloadRequest.empty() && option.changed.empty());
        Check(option.name.empty() && option.key.empty() && option.defaults.empty());
        AIOptionBase& base=option;
        base.SetType(ECustomAIType(t.Kind()));
        base.SetPreset(t.Preset());
        option.reloadRequest=t.Value(0);
        option.changed=t.Value(1);
        option.name=t.Value(2);
        option.key=t.Value(3);
        option.auxiliary=t.Data();
        option.controls=control;
    }
    template<class T> void ShowBase(const AIOption<T>& item) const {
        Check(item.controls==control);
        State(item.type,item.preset,item.auxiliary,item.controls!=nullptr);
        Text(item.reloadRequest);Text(item.changed);
        Text(item.name);Text(item.key);
    }
    void Show() const {
        switch (t.Kind()) {
        case 0:ShowBase(range);Word(floats::Bits(range.value.minimum));break;
        case 1:ShowBase(selection);Text(selection.value.Selected());break;
        case 2:ShowBase(number);Word(floats::Bits(number.value));break;
        case 3:ShowBase(string);Text(string.value);break;
        }
    }
    void Assign(U k,const std::string& s) { OptionSlot<32>(data,ECustomAIDiff(k))=s; }
    void Get(U k) const {
        auto it=data.find(ECustomAIDiff(k));
        if (it==data.end()) std::printf(" miss");
        else Text(it->second);
    }
    void Insert(U k,const std::string& s,U hint) {
        auto where=std::next(data.begin(),hint%(data.size()+1));
        auto entry=data.emplace_hint(where,ECustomAIDiff(k),s);
        Text(entry->second);
    }
    void Erase(U i,U j) {
        i%=data.size()+1;j%=data.size()+1;
        if (i>j) std::swap(i,j);
        auto it=data.erase(std::next(data.begin(),i),std::next(data.begin(),j));
        Word(it==data.end()?~0u:U(it->first));
    }
    static void Print(const Strings& map) {
        Word(U(map.size()));
        for (auto& entry:map) { Word(entry.first);Text(entry.second); }
    }
    void Dump() const { Print(data); }
    void Copy() {
        switch (t.Kind()) {
        case 0:{
            auto copy=range;
            ShowBase(copy);
            Word(floats::Bits(copy.value.minimum));
            Word(floats::Bits(copy.value.Default(ECAID_Easy)));
            break;
        }
        case 1:break;
        case 2:{
            auto copy=number;
            ShowBase(copy);
            Word(floats::Bits(copy.value));Word(floats::Bits(copy.defaults.at(ECAID_Easy)));
            break;
        }
        case 3:{
            auto copy=string;
            ShowBase(copy);
            Text(copy.value);Print(copy.defaults);
            break;
        }
        }
        Strings copy=data;
        Print(copy);
        copy.clear();
    }
    static void Limits() {
        CheckMapSize<32>(0x7fffffd);
        try { CheckMapSize<32>(0x7fffffe);std::abort(); }
        catch (const std::length_error& error) { std::puts(error.what()); }
    }
};
} // namespace customaiowners

int main(int argc,char** argv) { return customaiowners::Run<customaiowners::Native>(argc,argv); }