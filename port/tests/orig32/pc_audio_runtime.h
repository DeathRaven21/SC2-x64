#pragma once
// The PC game includes its own 32-bit event runtime. Run only the audio
// portion in the existing original-PC comparison harness. Never open a
// playback or recording device here. The native player owns the speakers.
#include "../../src/moho/PCProjectPlayback.h"
#include "classic_locale.h"
#include "bvser.h"
#include "statvalues.h"
#include <windows.h>
#include <mmsystem.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace pcaudio {
using U=uint32_t;
using Frame=Moho::audio::ProjectFrame;
using Page=Moho::audio::PCPlaybackPage;
using bvser32::Word;
using bvser32::Slot;

static void* __stdcall allocateMemory(U n,U) { return std::malloc(n?n:1); }
static void* __stdcall resizeMemory(void* p,U n,U) { return std::realloc(p,n?n:1); }
static void __stdcall releaseMemory(void* p,U) { std::free(p); }
static U __stdcall noPhysicalDevices() { return 0; }

static void setAudioServices() {
    // Only services used by the verified runtime and its streaming workers.
    // The game entry point, Steam, video and input are never started.
    SetImport(0x10c594c,(void*)noPhysicalDevices);
    SetImport(0x10c5950,(void*)noPhysicalDevices);
    auto library=GetModuleHandleW(L"kernel32.dll");
    SetImport(0x10c5324,(void*)GetProcAddress(library,"InterlockedExchange"));
    SetImport(0x10c5380,(void*)GetProcAddress(library,"InterlockedCompareExchange"));
    SetImport(0x10c546c,(void*)GetProcAddress(library,"InterlockedDecrement"));
    SetImport(0x10c5470,(void*)GetProcAddress(library,"InterlockedIncrement"));
    SetImport(0x10c5494,reinterpret_cast<void*>(&::InitializeCriticalSection));
    SetImport(0x10c534c,reinterpret_cast<void*>(&::InitializeCriticalSectionAndSpinCount));
    SetImport(0x10c5490,reinterpret_cast<void*>(&::DeleteCriticalSection));
    SetImport(0x10c5488,reinterpret_cast<void*>(&::EnterCriticalSection));
    SetImport(0x10c5484,reinterpret_cast<void*>(&::LeaveCriticalSection));
    SetImport(0x10c54b0,reinterpret_cast<void*>(&::Sleep));
    SetImport(0x10c5464,reinterpret_cast<void*>(&::QueryPerformanceCounter));
    SetImport(0x10c5468,reinterpret_cast<void*>(&::QueryPerformanceFrequency));
    SetImport(0x10c5588,reinterpret_cast<void*>(&::GetCurrentThreadId));
    SetImport(0x10c5560,reinterpret_cast<void*>(&::GetCurrentProcessId));
    SetImport(0x10c55a8,reinterpret_cast<void*>(&::GetTickCount));
    SetImport(0x10c5900,reinterpret_cast<void*>(&::timeGetTime));
    SetImport(0x10c54bc,reinterpret_cast<void*>(&::GetSystemInfo));
    SetImport(0x10c55b0,reinterpret_cast<void*>(&::GetSystemTimeAsFileTime));
    SetImport(0x10c5594,reinterpret_cast<void*>(&::GetProcessHeap));
    SetImport(0x10c558c,reinterpret_cast<void*>(&::HeapAlloc));
    SetImport(0x10c5590,reinterpret_cast<void*>(&::HeapFree));
    SetImport(0x10c541c,reinterpret_cast<void*>(&::HeapReAlloc));
    SetImport(0x10c552c,reinterpret_cast<void*>(&::GetLastError));
    SetImport(0x10c5320,reinterpret_cast<void*>(&::SetLastError));
    SetImport(0x10c5264,reinterpret_cast<void*>(&::TlsAlloc));
    SetImport(0x10c525c,reinterpret_cast<void*>(&::TlsGetValue));
    SetImport(0x10c5258,reinterpret_cast<void*>(&::TlsSetValue));
    SetImport(0x10c5260,reinterpret_cast<void*>(&::TlsFree));
    SetImport(0x10c5474,reinterpret_cast<void*>(&::MultiByteToWideChar));
    SetImport(0x10c523c,reinterpret_cast<void*>(&::WideCharToMultiByte));
    SetImport(0x10c55bc,reinterpret_cast<void*>(&::CloseHandle));
    SetImport(0x10c5574,reinterpret_cast<void*>(&::GetCurrentThread));
    SetImport(0x10c559c,reinterpret_cast<void*>(&::GetCurrentProcess));
    SetImport(0x10c54c0,reinterpret_cast<void*>(&::ResetEvent));
    SetImport(0x10c55b8,reinterpret_cast<void*>(&::CreateEventA));
    SetImport(0x10c5570,reinterpret_cast<void*>(&::CreateEventW));
    SetImport(0x10c55b4,reinterpret_cast<void*>(&::SetEvent));
    SetImport(0x10c55ac,reinterpret_cast<void*>(&::WaitForSingleObject));
    SetImport(0x10c548c,reinterpret_cast<void*>(&::WaitForMultipleObjects));
    SetImport(0x10c5410,reinterpret_cast<void*>(&::GetThreadPriority));
    SetImport(0x10c551c,reinterpret_cast<void*>(&::SetThreadPriority));
    SetImport(0x10c5388,reinterpret_cast<void*>(&::GetCurrentDirectoryA));
    SetImport(0x10c5370,reinterpret_cast<void*>(&::GetCurrentDirectoryW));
    SetImport(0x10c5554,reinterpret_cast<void*>(&::GetFileSize));
    SetImport(0x10c547c,reinterpret_cast<void*>(&::GetFileSizeEx));
    SetImport(0x10c5444,reinterpret_cast<void*>(&::GetFileAttributesA));
    SetImport(0x10c533c,reinterpret_cast<void*>(&::GetFileAttributesW));
    SetImport(0x10c5480,reinterpret_cast<void*>(&::SetFilePointer));
    SetImport(0x10c5368,reinterpret_cast<void*>(&::SetFilePointerEx));
    SetImport(0x10c5538,reinterpret_cast<void*>(&::CreateFileA));
    SetImport(0x10c5558,reinterpret_cast<void*>(&::CreateFileW));
    SetImport(0x10c5550,reinterpret_cast<void*>(&::ReadFile));
    SetImport(0x10c5384,reinterpret_cast<void*>(&::GetFullPathNameA));
    SetImport(0x10c55d0,reinterpret_cast<void*>(&::GetModuleHandleA));
    SetImport(0x10c5270,reinterpret_cast<void*>(&::GetACP));
    SetImport(0x10c54f0,reinterpret_cast<void*>(&::GetModuleHandleW));
    SetImport(0x10c5240,reinterpret_cast<void*>(&::GetModuleFileNameW));
    SetImport(0x10c53e4,reinterpret_cast<void*>(&::GetModuleFileNameA));
    SetImport(0x10c54c8,reinterpret_cast<void*>(&::GetProcAddress));
    SetImport(0x10c530c,reinterpret_cast<void*>(&::GetVersionExA));
    SetImport(0x10c54e8,reinterpret_cast<void*>(&::GetVersionExW));
    SetImport(0x10c544c,reinterpret_cast<void*>(&::CompareStringA));
    SetImport(0x10c5448,reinterpret_cast<void*>(&::CompareStringW));
    SetImport(0x10c53d0,reinterpret_cast<void*>(&::LCMapStringA));
    SetImport(0x10c53d4,reinterpret_cast<void*>(&::LCMapStringW));
    SetImport(0x10c5440,reinterpret_cast<void*>(&::GetLocaleInfoA));
    SetImport(0x10c5274,reinterpret_cast<void*>(&::GetLocaleInfoW));
    SetImport(0x10c5430,reinterpret_cast<void*>(&::GetStringTypeA));
    SetImport(0x10c53dc,reinterpret_cast<void*>(&::GetStringTypeW));
    SetImport(0x10c53d8,reinterpret_cast<void*>(&::GetCPInfo));
    SetImport(0x10c53ec,reinterpret_cast<void*>(&::GetOEMCP));
    SetImport(0x10c53f0,reinterpret_cast<void*>(&::IsValidCodePage));
    SetImport(0x10c5344,reinterpret_cast<void*>(&::VirtualQuery));
    SetImport(0x10c5498,reinterpret_cast<void*>(&::CreateThread));
    SetImport(0x10c549c,reinterpret_cast<void*>(&::GetExitCodeThread));
    SetImport(0x10c53a4,reinterpret_cast<void*>(&::ExitThread));
    SetImport(0x10c54a0,reinterpret_cast<void*>(&::ResumeThread));
    SetImport(0x10c5254,reinterpret_cast<void*>(&::CreateSemaphoreW));
    SetImport(0x10c5598,reinterpret_cast<void*>(&::CreateSemaphoreA));
    SetImport(0x10c55a4,reinterpret_cast<void*>(&::ReleaseSemaphore));
    SetImport(0x10c54d4,reinterpret_cast<void*>(&::CreateMutexW));
    SetImport(0x10c555c,reinterpret_cast<void*>(&::CreateMutexA));
    SetImport(0x10c5564,reinterpret_cast<void*>(&::ReleaseMutex));
    SetImport(0x10c557c,reinterpret_cast<void*>(&::GetProcessAffinityMask));
    SetImport(0x10c5578,reinterpret_cast<void*>(&::SetThreadAffinityMask));
    SetImport(0x10c54f4,reinterpret_cast<void*>(&::SleepEx));
}

// The game asks its virtual filesystem for the two event projects. Resolve
// them relative to the verified installation, even with a Unicode game root.
static stats32::Text* __thiscall resolveProject(U,stats32::Text* out,const char* path,U) {
    const char* name=std::strrchr(path,'/');
    const char* local="";
    if (name && !std::strcmp(name,"/sc2.fev")) local="../sounds/win/fmod/SC2.fev";
    if (name && !std::strcmp(name,"/sc2_dlc1.fev")) local="../sounds/win/fmod/SC2_DLC1.fev";
    stats32::Init(*out,local);
    return out;
}
static void __cdecl studioOnce(U,U) {}
static void __cdecl audioTrace(const char*,...) {}
static bool setupProjects(U system) {
    constexpr U manager=0x1936e20;
    bvser32::Redirect();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(audioTrace));
    HookJump(0x47b920,reinterpret_cast<void*>(studioOnce));
    static U methods[]{0,0,0,P(reinterpret_cast<void*>(resolveProject))};
    static U table=P(methods),disk[23]{};
    disk[22]=P(&table);
    Word(0x18ca488)=P(disk);
    if (Call(0x50fd20)!=manager) return false;
    Word(manager)=system;
    Call(0x510bc0,{0,0,0,0,0,manager}); // Stock SoundManager::LoadFEV
    Word(manager)=0;
    U projects=0;
    return !Call(Slot(system,13),{},{system,P(&projects)}) && projects==2;
}

// The no-sound driver runs the final speaker mix on the update thread.
// Forward that one block to the player's normal audio queue.
static Frame::Response* destination=nullptr;
static U mixed=0,speakers=2;
static bool widthError=false;
static U __stdcall outputMix(U,const float* in,float* out,U frames,int channels,U) {
    if (channels!=int(speakers) || !out || !in || frames>Frame::frames) {
        widthError=true;
        return 1;
    }
    auto bytes=frames*speakers*sizeof(float);
    if (destination) {
        if (mixed+frames>Frame::frames) return 1;
        std::memcpy(destination->samples+mixed*speakers,in,bytes);
        mixed+=frames;
    }
    if (out!=in) std::memmove(out,in,bytes);
    return 0;
}

struct Runtime {
    U events=0,core=0,master=0,compressor=0;
    bool initialized=false;
    ~Runtime() {
        if (initialized) Call(Slot(events,1),{},{events});
    }
    U open(U layout=2) {
        if (!Frame::Supported(layout)) return 16;
        speakers=layout;
        // Game audio globals, allocator, event system and software mixer.
        Call(0x109857f);
        Call(0xe36953,{0,0x15a0bb0});
        Call(0xe2dc27,{0,0x15ab020});
        Call(0x10985b5);
        Call(0x10985bf);
        Call(0x10985c9);
        if (Call(0xe27400,{},{0,0,P((void*)allocateMemory),P((void*)resizeMemory),
                              P((void*)releaseMemory),~0u})) return 10;
        if (Call(0xdedab0,{},{P(&events)}) || !events) return 11;
        U version=0,output=0,drivers=0;
        if (Call(Slot(events,5),{},{events,P(&version)}) || version!=0x42603) return 12;
        if (Call(Slot(events,7),{},{events,P(&core)}) || !core) return 13;
        if (Call(0xe2a51b,{},{core,4}) || Call(0xe2a53f,{},{core,P(&output)}) || output!=4)
            return 14;
        char name[256]{};
        if (Call(0xe2a563,{},{core,P(&drivers)}) || !drivers ||
            Call(0xe2a587,{},{core,0,P(name),sizeof name,0}) || std::strcmp(name,"NoSound Driver"))
            return 15;
        // The no-sound driver defaults to raw channels. Match the player's
        // stereo, 5.1 or 7.1 master when creating the PC software mixer.
        U mode=speakers==8?6u:speakers==6?5u:2u;
        if (Call(0xe2a7f7,{},{core,mode}) || Call(0xe2abe9,{},{core,65536,8}) ||
            Call(0xe2a6a1,{},{core,Frame::rate,2,0,0,1}) ||
            Call(0xe2a704,{},{core,Frame::frames,4})) return 16;
        if (Call(Slot(events,0),{},{events,Frame::voices,0x83,0,0})) return 17;
        initialized=true;
        if (Call(0xe2a53f,{},{core,P(&output)}) || output!=4) return 18;
        if (!setupProjects(events)) return 19;
        if (Call(0xe2af97,{},{core,P(&master)}) || !master) return 20;
        // Insert the game's system compressor before the output tap.
        if (Call(0xe2ae59,{},{core,0x11,P(&compressor)}) || !compressor ||
            Call(0xe2b070,{},{core,compressor,0})) return 22;
        U desc[40]{},monitor=0;
        std::strcpy(reinterpret_cast<char*>(desc),"Speaker output");
        desc[8]=1;
        desc[13]=P((void*)outputMix);
        if (Call(0xe2ae32,{},{core,P(desc),P(&monitor)}) || !monitor ||
            Call(0xe2b070,{},{core,monitor,0})) return 21;
        return 0;
    }
    bool render(Frame::Response& reply) {
        mixed=0;
        widthError=false;
        destination=&reply;
        auto result=Call(Slot(events,2),{},{events});
        destination=nullptr;
        if (result || widthError || (mixed && mixed!=Frame::frames)) return false;
        if (!mixed) std::memset(reply.samples,0,sizeof(reply.samples));
        return !Call(0xe2c08e,{},{master,P(&reply.channels)});
    }
};
} // namespace pcaudio
