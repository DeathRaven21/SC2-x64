#include "../moho/SimWorkerHost.h"
#include "gpg/Win32.h"
#include <system_error>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace Moho {
void SimWorkerHost::NameThread(const char* name) { gpg::NameCurrentThread(name); }
void SimWorkerHost::SetPriority(int value) { SetThreadPriority(GetCurrentThread(),value); }
void* SimWorkerHost::CreateSignal(bool manual) {
    auto event=CreateEventW(nullptr,manual,FALSE,nullptr);
    if (!event) throw std::system_error(int(GetLastError()),std::system_category(),"driver event");
    return event;
}
void SimWorkerHost::SetSignal(void* event,bool active) {
    if (active) SetEvent(event);
    else ResetEvent(event);
}
void SimWorkerHost::CloseSignal(void* event) noexcept {
    if (event) CloseHandle(event);
}
void SimWorkerHost::WaitSignal(void* event,unsigned ms) { WaitForSingleObject(event,ms); }

bool SimWorkerHost::SystemVersion(SimWorkerVersion& out) {
    OSVERSIONINFOW os{};
    os.dwOSVersionInfoSize=sizeof os;
    if (!GetVersionExW(&os)) return false;
    out={os.dwPlatformId,os.dwMajorVersion,os.dwMinorVersion,os.szCSDVersion};
    return true;
}
std::uint32_t SimWorkerHost::ProcessMask() {
    DWORD_PTR allowed=0,system=0;
    GetProcessAffinityMask(GetCurrentProcess(),&allowed,&system);
    return std::uint32_t(allowed);
}
unsigned SimWorkerHost::ProcessorCount() {
    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    return system.dwNumberOfProcessors;
}
bool SimWorkerHost::ProcessorNode(unsigned index,unsigned& node) {
    UCHAR value=0;
    if (!GetNumaProcessorNode(UCHAR(index),&value)) return false;
    node=value;
    return true;
}
bool SimWorkerHost::NodeMask(unsigned index,std::uint64_t& mask) {
    ULONGLONG value=0;
    if (!GetNumaNodeProcessorMask(UCHAR(index),&value)) return false;
    mask=value;
    return true;
}
void SimWorkerHost::PinThread(std::uint32_t bit) { SetThreadAffinityMask(GetCurrentThread(),bit); }
} // namespace Moho
