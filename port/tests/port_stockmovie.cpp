// Decode the supplied menu and loading movies using the same service as the native
// frontend, with a manual frame clock and padded destinations.
#include "../src/moho/UsmVideo.h"
#include "../src/moho/VirtualFileSystem.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>
#include <stdexcept>
#include <vector>

namespace {
using namespace Moho;
struct Clock final : MovieCounter {
    std::uint64_t now=0;
    std::uint64_t Frequency() override { return 30000; }
    std::uint64_t Now() override { return now; }
};
void Check(bool ok,const char* what) {
    if (!ok) throw std::runtime_error(what);
}
void Run(const char* dir,const char* name,unsigned expected) {
    std::printf("File %s\n",name);
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    auto* disk=DISK_GetFileSystem();
    disk->AddSearchPath(dir,"/movies",true);
    auto path=disk->Resolve((std::string("/movies/")+name+".usm").c_str());
    Check(!path.empty(),"movie path");
    Clock time;
    auto service=CreateUsmVideoHost();
    MovieRuntime runtime;
    runtime.clock=&time;
    runtime.Initialize(*service);
    MovieDecoder movie;
    Check(movie.Open(runtime,path.c_str()),"open video");
    MovieInfo info;
    Check(movie->Info(info)==1 && info.tracks==1 && info.width==1280 && info.height==720 &&
          info.frames==expected && info.rateMilli==30000,"video track");
    movie->Prepare();
    std::array<std::vector<unsigned char>,3> data;
    std::array<MoviePlane,3> surfaces{};
    for (unsigned i=0;i<3;++i) {
        auto w=info.width/(i?2:1),h=info.height/(i?2:1),stride=w+16;
        data[i].assign(stride*h,0xcd);
        surfaces[i]={data[i].data(),unsigned(data[i].size()),stride};
    }
    auto checksum=[&] {
        std::uint64_t hash=14695981039346656037ull;
        for (unsigned i=0;i<3;++i) {
            auto w=info.width/(i?2:1),h=info.height/(i?2:1);
            for (unsigned y=0;y<h;++y) {
                auto* row=data[i].data()+y*surfaces[i].pitch;
                Check(std::all_of(row+w,row+w+16,[](auto c) {return c==0xcd;}),"row pitch");
                for (unsigned x=0;x<w;x+=5) hash=(hash^row[x])*1099511628211ull;
            }
        }
        return hash;
    };
    movie->Start();
    std::uint64_t first=0,previous=0;
    unsigned changes=0;
    for (unsigned i=0;i<info.frames;++i) {
        movie->Update();
        Check(movie->Decode()==1 && movie->FrameReady()==1,"scheduled video frame");
        Check(!movie->Decode(),"frame overwritten");
        movie->CopyFrame(surfaces);
        Check(!movie->FrameReady(),"duplicate presentation");
        auto hash=checksum();
        if (!i) first=hash;
        else if (previous!=hash) ++changes;
        previous=hash;
        if (i%300==0 || i+1==info.frames) std::printf("frame %u %016llx\n",i,(unsigned long long)hash);
        if (i==10) {
            movie->Pause(true);
            time.now+=2000;
            movie->Update();
            Check(!movie->Decode() && !movie->FrameReady(),"paused video");
            movie->Pause(false);
        }
        time.now+=1000+(i==0);
    }
    movie->Update();
    Check(movie->Status()==MovieCodec::Ended && changes>0,"end of movie");
    movie->Stop();
    movie->Start();
    movie->Update();
    Check(movie->Decode() && movie->FrameReady(),"rewind");
    movie->CopyFrame(surfaces);
    Check(checksum()==first,"first frame after rewind");
    movie->Stop();
    movie.Close();
    runtime.Shutdown();
    DISK_SetFileSystem({});
    std::printf("Stock movie %ux%u frames %u changes %u pause and restart passed\n",
                info.width,info.height,info.frames,changes);
}
} // namespace
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        for (auto* movie:{"fmv_frontend","UEF_load","cybran_load","illuminate_load"})
            Run(argv[1],movie,1600);
        Run(argv[1],"FMV_CREDITS",7200);
        return 0;
    }
    catch (const std::exception& e) { std::fprintf(stderr,"stockmovie %s\n",e.what());return 1; }
}
