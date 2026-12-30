// Decode the supplied movies and portraits using the same service as the native
// frontend, with a manual frame clock and padded destinations.
#include "../src/moho/UsmVideo.h"
#include "../src/moho/MovieSystem.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/UsmSubtitles.h"
#include "../src/moho/UsmDct.h"
#include <cmath>
#include <cstring>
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
    unsigned rate=30000;
    std::uint64_t Frequency() override { return rate; }
    std::uint64_t Now() override { return now; }
};
void Check(bool ok,const char* what) {
    if (!ok) throw std::runtime_error(what);
}
void CheckMovieTransform() {
    // The streams can scale a non-zero symbol to zero. A negative symbol
    // has the same magnitude as its positive counterpart after scaling.
    Check(usm::Dequantize(1,true,3,2)==0 && usm::Dequantize(-1,true,3,2)==0,
          "zero coefficient");
    Check(usm::Dequantize(3,true,5,5)==9 && usm::Dequantize(-3,true,5,5)==-9,
          "intra coefficient sign");
    Check(usm::Dequantize(2,false,3,4)==3 && usm::Dequantize(-2,false,3,4)==-3,
          "predicted coefficient sign");
    Check(usm::Dequantize(1,true,4,4)==1 && usm::Dequantize(-1,true,4,4)==-1,
          "even coefficient");
    Check(usm::DC(3)==0 && usm::DC(4)==1 && usm::DC(-4)==-1 &&
          usm::DC(12)==2 && usm::DC(-12)==-2,"DC rounding");
    // Compare to the direct cosine sum, keeping the test independent of
    // the decoder's factorization, layout and precomputed scale factors.
    double basis[8][8];
    for (int k=0;k<8;++k)
        for (int x=0;x<8;++x)
            basis[k][x]=k==0 ? std::sqrt(1./8.) : .5*std::cos((2*x+1)*k*std::acos(-1.)/16.);
    for (int k=0;k<64;++k) {
        int block[64]={};
        const int ac=(k&1) ? -163 : 177;
        block[k]=ac;
        block[0]+=800;
        usm::InverseDCT(block);
        for (int y=0;y<8;++y) {
            for (int x=0;x<8;++x) {
                double v=100.+ac*basis[k/8][y]*basis[k%8][x];
                Check(std::abs(block[y*8+x]-v)<.5001,"movie transform");
            }
        }
    }
    // A mixed block can land exactly between two samples. Coefficient
    // four contributes +0.125 or -0.125 along each row.
    int tie[64]={};
    tie[0]=7;
    tie[4]=3;
    usm::InverseDCT(tie);
    Check(tie[0]==1 && tie[1]==0,"mixed coefficient tie");
}
void CheckCaptions() {
    UsmSubtitles tracks;
    unsigned char cue[]={
        0,0,0,0, 30,0,0,0, 2,0,0,0, 3,0,0,0, 5,0,0,0,
        'A',0xc3,0xa9,0,0
    };
    char line[8]{};
    auto read=[&](int id,unsigned frame,const char* text,unsigned size=sizeof line) {
        std::fill_n(line,sizeof line,'!');
        tracks.Copy(id,frame,30000,line,size);
        Check(!std::memcmp(line,text,std::strlen(text)+1),"subtitle text");
        if (size<sizeof line) Check(line[size]=='!',"subtitle buffer boundary");
    };
    Check(!tracks.Add(nullptr,0) && !tracks.Add(cue,19) &&
          !tracks.Add(cue,sizeof cue-1),"incomplete subtitle");
    cue[4]=0;
    Check(!tracks.Add(cue,sizeof cue),"zero subtitle time base");
    cue[4]=30;
    Check(tracks.Add(cue,sizeof cue),"subtitle packet");
    // A different time base and a final line without a terminator.
    cue[0]=3;
    cue[4]=60;
    cue[16]=1;
    cue[20]='B';
    Check(tracks.Add(cue,21),"unterminated final subtitle");
    read(0,1,"");
    read(0,2,"A\xc3\xa9");
    read(0,4,"A\xc3\xa9");
    read(0,5,"");
    read(3,0,"");
    read(3,1,"B");
    read(3,2,"B");
    read(3,3,"");
    read(-1,2,"");
    read(7,2,"");
    read(0,2,"A",3);
    read(0,2,"",1);
    tracks.Copy(0,2,30000,nullptr,0);
}

void Run(const char* dir,const char* name,unsigned expected,unsigned rate=30000,unsigned w=1280,unsigned h=720) {
    std::printf("File %s\n",name);
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    auto* disk=DISK_GetFileSystem();
    disk->AddSearchPath(dir,"/movies",true);
    auto path=disk->Resolve((std::string("/movies/")+name+".usm").c_str());
    Check(!path.empty(),"movie path");
    Clock time;
    time.rate=rate;
    auto service=CreateUsmVideoHost();
    MovieSystem system;
    system.device=&CD3DDevice::Get();
    auto& runtime=system.runtime;
    runtime.clock=&time;
    runtime.Initialize(*service);
    if (!std::strcmp(name,"PH_Brain"))
        Check(system.Duration("/movies/PH_Brain.sfd")==std::nextafter(20.f,0.f),
              "campaign duration and rounding");
    MovieDecoder movie;
    Check(movie.Open(runtime,path.c_str()),"open video");
    MovieInfo info;
    Check(movie->Info(info)==1 && info.tracks==1 && info.width==w && info.height==h &&
          info.frames==expected && info.rateMilli==rate,"video track");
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
    // Keep the delayed update under the timer's half-second reset
    // threshold even on the slower campaign portraits.
    const unsigned delayed=std::min(10u,rate/2500);
    std::uint64_t first=0,previous=0,catchup=0;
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
        if (i==delayed) catchup=hash;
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
    // A delayed display must not turn a movie into slow motion.
    // Decode through the same reference pictures as linear playback.
    time.now+=1000*delayed;
    movie->Update();
    for (unsigned i=1;i<=delayed;++i) {
        Check(movie->Decode(),"late video frame");
        Check(bool(movie->FrameReady())==(i==delayed),"late frame presentation");
    }
    movie->CopyFrame(surfaces);
    Check(checksum()==catchup,"catch up after a late display frame");
    Check(movie->Decode() && !movie->FrameReady(),"no early frame after catch-up");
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
        CheckMovieTransform();
        CheckCaptions();
        for (auto* movie:{"fmv_frontend","UEF_load","cybran_load","illuminate_load"})
            Run(argv[1],movie,1600);
        Run(argv[1],"FMV_CREDITS",7200);
        Run(argv[1],"PH_Brain",240,12000,192,192);
        Run(argv[1],"U1_NIS_VICTORY_010_SD_0070",14,12000,192,192);
        Run(argv[1],"U6_NIS_OP_010_GR_0020",123,29970,200,200);
        return 0;
    }
    catch (const std::exception& e) { std::fprintf(stderr,"stockmovie %s\n",e.what());return 1; }
}
