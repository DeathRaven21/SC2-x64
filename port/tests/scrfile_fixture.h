#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace scrfile {
using U=std::uint32_t;
static std::string data;
static int selected=-1;
static void Check(bool value) { if (!value) std::abort(); }
static std::string Narrow(const wchar_t* s) {
    std::string text;
    while (*s) text+=char(*s++);
    return text;
}
static void ListCreated(int id,int x,int y,int width,int height,U flags,const wchar_t* name) {
    std::printf("list %d %d,%d %d,%d %x %s\n",id,x,y,width,height,flags,Narrow(name).c_str());
}
static void Images(int w,int h,bool mask,int count) {
    std::printf("icons %d,%d,%d,%d\n",w,h,int(mask),count);
}
static void ImagePath(const wchar_t* path,int type) {
    std::printf("img %s,%d\n",Narrow(path).c_str(),type);
}
static void Column(int id,const wchar_t* s,int format,int width) {
    std::printf("col %d,%s,%d,%d\n",id,Narrow(s).c_str(),format,width);
}
static void Counted(int n) {
    selected=-1;
    std::printf(" C%d",n);
}
static int Next(int start,int geom,int mask) {
    Check(start==-1 && geom==1 && mask==4);
    std::printf(" N%d",selected);
    return selected;
}
static void Select(int row,int state,int mask) {
    Check(state==6 && mask==6);
    selected=row;
    std::printf(" S%d",row);
}
static void Visible(int row) { std::printf(" V%d",row); }
static void Refreshed(int row) { std::printf(" R%d",row); }
static void Width(int index,int width) { std::printf(" W%d,%d",index,width); }
static void Saved(const std::string& key,const std::vector<std::string>& values) {
    Check(key=="Options.Debug.Breakpoints");
    std::printf(" P%u",unsigned(values.size()));
    for (auto& s:values) std::printf("|%s",s.c_str());
}
static void Style(U fg,U bg,int point,int family,int style,int weight,bool underline,const wchar_t* face,int encoding) {
    std::printf(" A%x,%x %d,%d,%d,%d,%d,%s,%d",fg,bg,point,family,style,weight,
                int(underline),Narrow(face).c_str(),encoding);
}
static void Text(const wchar_t* s) {
    U h=0;
    while (*s) h=h*131u+U(*s++);
    std::printf(" %x",h);
}
static void Start();
static void Finish();
static void Load(const std::string& path);
static void Action(unsigned op,int line,const std::string& find);
static void Show();
static int Run(unsigned n) {
    Start();
    U seed=0x48102915;
    auto Rand=[&] { seed=seed*1664525u+1013904223u;return seed>>4; };
    const char* paths[]={"","missing","cannot-open","/data/sample.lua","/data/other.lua"};
    const char* words[]={"","needle","NEEDLE","  a","abc","text","fail","\xc3\xa9"};
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        if (i%19==0) {
            U trial=i/19;
            data="abc\tdef\n\tneedle\n\t\t\ntext\xc3\xa9\tabc\nNEEDLE\nneedle\n\n";
            switch (trial%8) {
            case 0:data+="last (omitted)";break;
            case 1:data+=std::string("two\0parts\n",10);break;
            case 2:data+=std::string(1023,'#')+'\n';break;
            case 3:data="";break;
            case 4:data="\n\n";break;
            case 5:data+="\t\t\t\t tabbed\ttext\n";break;
            case 6:data="only one unterminated";break;
            default:data+=std::string(73,'\t')+'\n';break;
            }
            Load(paths[trial%7==1?0:trial%7==2?1:trial%7==3?2:trial%2?4:3]);
        }
        unsigned op=i<19?i:Rand()%17;
        int line=i<19?(i==5 || i==9?1:2):int(Rand()%12)-1;
        Action(op,line,words[i<19?1:Rand()%8]);
        Show();
        std::putchar('\n');
    }
    Finish();
    return 0;
}
} // namespace scrfile
