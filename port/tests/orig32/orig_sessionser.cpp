#include "session_save.h"
#include "vector_unwind.h"

namespace sessionser {
struct Original {
    U type,sets;
    Original() {
        bvser32::Redirect();
        vector32::Cleanup(0xa92790,{0xa92822});
        for (U f:{0xa8ddc0,0xa8ddf0,0xa904f0,0xa8de20}) Call(f);
        Register();
        type=Lookup(0x157023c);
        sets=Lookup(0x1570e30);
        Check(type==0x18f0818 && Word(type+8)==16 && Word(type+12)==2);
        Check(sets==0x193c110 && Word(sets+8)==12 && Word(sets+12)==1);
        Check(Word(type+28)==0xa8dd80 && Word(type+20)==0xa8dda0);
        Check(Word(sets+28)==0xa91220 && Word(sets+20)==0xa913e0);
        Check(Call(0xa94420)==sets && Call(0xa7e680)==type);
        U funcs[24]{};
        Call(0xa904d0,{P(funcs)});
        for (U j=0;j<6;++j) {
            Check(bool(Word(type+0x48+j*4))==(j%3!=1) && !Word(sets+0x48+4*j));
            Check(Word(type+0x48+j*4)==funcs[18+j]);
        }
        auto name=Call(Slot(type,3),{0,type}),mapName=Call(Slot(sets,3),{0,sets});
        Check(Call(0xb5c9c0,{},{name})==type && Call(0xb5c9c0,{},{mapName})==sets);
        std::printf("%s %s\n",reinterpret_cast<const char*>(name),reinterpret_cast<const char*>(mapName));
        U ref[2]{};
        Call(0xa92090,{},{P(ref)});
        Check(ref[0] && ref[1]==type && Call(0xa7e160,{},{P(ref)})==ref[0]);
        Call(0xa92130,{},{ref[0]});
        Call(0xa92130,{},{0});
        Record placed;
        Call(0xa92170,{},{P(ref),P(&placed)});
        Check(ref[0]==P(&placed) && ref[1]==type);
        Insert(placed,{9,"group"});
        Call(0xa921f0,{},{P(&placed)});
        Check(!placed.head && !placed.count);
        Call(0xa92170,{},{P(ref),0});
        Check(!ref[0] && ref[1]==type);
        U p=Call(0xefe00e,{},{sizeof(Record)});
        Check(Call(0xa8d530,{0,0,0,0,p})==p);
        auto& owned=*reinterpret_cast<Record*>(p);
        Insert(owned,{7,"a long saved group name"});
        Check(Call(0xa922a0,{p},{1})==p);
    }
    ~Original() {
        for (U fn:{0xa8dcb0,0xa8dd10,0xa93530}) {
            U data[25]{};
            Call(0xb5cb00,{0,P(data)});
            data[0]=Word(fn==0xa93530 ? sets:type);
            if (fn!=0xa93530) Call(0xa8dd50,{P(data)});
            Call(fn,{0,P(data),0,0,P(data)},{0});
            Check(data[0]==0x131f4a4);
        }
        Finish();
    }
    void VerifyReverse(const Record& data,const Values& expected) {
        U it=0;
        Call(0xa92030,{P(&it),data.head});
        for (auto entry=expected.rbegin();entry!=expected.rend();++entry) {
            if ((entry-expected.rbegin())&1) Check(Call(0xa92050,{0,0,0,0,P(&it)})==P(&it));
            else Call(0xa92b40,{0,0,P(&it)});
            U p=Call(0xa92040,{P(&it)});
            Check(p==it && p!=data.head && Word(p+12)==entry->first);
            const auto& text=*reinterpret_cast<reftest::Text*>(p+16);
            Check(std::string(reftest::Data(text),text.size)==entry->second);
        }
        Check(it==Word(data.head));
    }
    void Save(FILE* f,U n) {
        std::vector<Record> records(n);
        bvser32::Writer a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            auto& data=records[i];
            U p=P(&data),version=Version(i);
            Check(Call(0xa8d530,{0,0,0,0,p})==p);
            for (auto& entry:Inputs(i)) Insert(data,entry);
            auto expected=Expected(i);
            Verify(data,expected);
            VerifyReverse(data,expected);
            data.version2=version<2;
            switch (i%8) {
            case 7: a.Write(type,&data); break;
            case 1: Call(0xa92e60,{version,P(&a),0,0,0,p});break;
            case 2: Call(0xa93790,{version,P(&a),0,0,0,p});break;
            case 3: Call(0xa93d30,{0,0,0,0,0,p},{P(&a),version});break;
            default: Call(0xa8dda0,{},{P(&a),p,version,0});break;
            }
            Check(data.version2==(version>=2));
            if (i%3==0) a.Write(sets,&data);
            else if (i%3==1) Check(Call(0xa94290,{0,0,0,0,0,P(&a)},{p,0})==P(&a));
            else Call(0xa943e0,{},{P(&a),p,0});
            for (U j=0;j<3;++j) {
                U owner[2]{};
                Shared ref{j==2?0:p,0};
                if (j==0) Check(Call(0xa7cd00,{P(&ref),P(owner),0,0,P(&a)})==P(&a));
                if (j==1) Call(0xa7d2a0,{P(&a),P(owner)},{P(&ref)});
                if (j==2) Check(Call(0xa7ddd0,{P(&ref),P(owner)},{P(&a)})==P(&a));
            }
            Check(data.version2);
        }
        for (U i=0;i<n;++i) {
            U p=P(&records[i]);
            if (i%3==0) Call(0xa8d5c0,{p});
            else if (i%3==1) Call(0xa922f0,{p});
            else Check(Call(0xa922a0,{p},{0})==p);
            Check(!records[i].head && !records[i].count);
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Record data;
        U p=P(&data);
        Call(0xa8d530,{0,0,0,0,p});
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            auto expected=Expected(i);
            U version=Version(i);
            data.version2=version<2;
            switch (i%8) {
            case 7: a.Read(type,&data);break;
            case 1: Call(0xa92e50,{version,0,0,0,P(&a),p});break;
            case 2: Call(0xa93780,{version,0,0,0,P(&a),p});break;
            case 3: Call(0xa93ce0,{0,0,0,0,P(&a),p},{version});break;
            default: Call(0xa8dd80,{},{P(&a),p,version,0});break;
            }
            Check(data.version2==(version>=2));
            Verify(data,expected);
            U ref[]{p,sets};
            reftest::Text result;
            Call(Slot(sets,4),{0,sets},{P(&result),P(ref)});
            Lexical(std::string(reftest::Data(result),result.size),data.count);
            Insert(data,{3,"obsolete"});
            if (i%3==0) a.Read(sets,&data);
            else if (i%3==1) Check(Call(0xa94250,{P(&a)},{p,0})==P(&a));
            else Call(0xa943b0,{0,0,0,0,P(&a)},{p,0});
            Verify(data,expected);
            Shared one,two;
            U owner[2]{};
            Check(Call(0xa7ca30,{P(owner),P(&one),0,0,P(&a)})==P(&a));
            Call(0xa7d290,{P(owner),P(&two)},{P(&a)});
            Check(one.ptr && one.ptr==two.ptr && one.control && one.control==two.control);
            Check(Call(0xa7dc60,{},{P(&a),P(&two),P(owner)})==P(&a));
            Check(!two.ptr && !two.control);
            auto& shared=*reinterpret_cast<Record*>(one.ptr);
            Verify(shared,expected);
            Check(shared.version2);
            Release(one);
            while (!expected.empty()) {
                U start=(i*13+7)%expected.size();
                U length=1+i%(expected.size()-start);
                U first=Word(data.head),last,after=0;
                for (U j=0;j<start;++j) Call(0xa911c0,{0,0,P(&first)});
                last=first;
                for (U j=0;j<length;++j) Call(0xa911c0,{0,0,P(&last)});
                Call(0xa91700,{0,0,0,0,p,P(&after)},{first,last});
                Check(after==last);
                expected.erase(expected.begin()+start,expected.begin()+start+length);
                Verify(data,expected);
            }
        }
        Call(0xa8d5c0,{p});
    }
};
} // namespace sessionser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<sessionser::Original>(argc>1?std::atoi(argv[1]):128,"sessionser32.tmp");
}
