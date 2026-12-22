#include "../moho/SpecialFileLua.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Moho {
SpecialFileSearch& SpecialFileSearch::Get() {
    struct Search final : SpecialFileSearch {
        Handle First(const wchar_t* pattern,Entry& result) override {
            WIN32_FIND_DATAW data{};
            auto h=FindFirstFileW(pattern,&data);
            if (h!=INVALID_HANDLE_VALUE) result={(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=0,data.cFileName};
            return reinterpret_cast<Handle>(h);
        }
        bool Next(Handle h,Entry& result) override {
            WIN32_FIND_DATAW data{};
            if (!FindNextFileW(reinterpret_cast<HANDLE>(h),&data)) return false;
            result={(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=0,data.cFileName};
            return true;
        }
        unsigned LastError() override { return GetLastError(); }
        void Close(Handle h) override { FindClose(reinterpret_cast<HANDLE>(h)); }
    };
    static Search search;
    return search;
}
} // namespace Moho