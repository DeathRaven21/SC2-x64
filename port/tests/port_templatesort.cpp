#include "BuildTemplateSort.h"
#include "templatesort_fixture.h"

namespace templatesort {
using namespace Moho;
struct Native {
    static void Sort(const Input& entries,U kind) {
        BuildTemplate source;
        for (auto& e:entries)
            source.Add({{float(source.mTemplate.size()),floats::FromBits(e.y),floats::FromBits(e.z)},e.index,e.name});
        auto& values=source.mTemplate;
        // Exercise the sort with raw signaling offsets independently of
        // the x87 copies that normally occur when inserting entries.
        for (U i=0;i<values.size();++i) values[i].offset.y=floats::FromBits(entries[i].y);
        auto first=values.begin(),last=values.end();
        detail::TemplateSorter sorter;
        if (kind==1 || kind==2) sorter.Sort(first,last,int(kind-1));
        else if (kind==3) {
            for (int i=int(values.size()/2);i-->0;) sorter.Sift(first,i,int(values.size()),first[i]);
            if (last-first>1) sorter.PopHeap(first,last--);
            while (last-first>1) sorter.PopHeap(first,last--);
        } else if (kind==4 && last-first>2) {
            auto bounds=sorter.Partition(first,last);
            std::printf(" %u:%u",U(bounds.first-first),U(bounds.second-first));
        } else if (kind==5 && last-first>1) {
            detail::TemplateMoves::Swap(first,last-1);
        } else if (kind==6 && last-first>1) {
            detail::TemplateMoves::Shift(first,last-1,last);
        } else SortTemplate(values);
        for (auto& e:values)
            Record(entries,e.offset.x,floats::Bits(e.offset.y),floats::Bits(e.offset.z),e.index,e.name);
    }
};
} // namespace templatesort
int main(int argc,char** argv) { return templatesort::Run<templatesort::Native>(argc,argv); }
