#pragma once
#include "VirtualFileSystem.h"

namespace Moho {
// One stock data root for the application lifetime. The title and the
// simulation publish their own search paths but share the mounted packages.
class StockGameData {
public:
    explicit StockGameData(const std::string& root);
    StockGameData(const StockGameData&)=delete;
    StockGameData& operator=(const StockGameData&)=delete;
    ~StockGameData();

    unsigned Packages() const { return unsigned(files->Paths().size()); }
    unsigned Entries() const { return checked; }
    static std::unique_ptr<CVirtualFileSystem> Open() {
        if (!current) return {};
        return std::make_unique<CVFSImpl>(*current);
    }
private:
    inline static const CVFSImpl* current=nullptr;
    std::unique_ptr<CVFSImpl> files;
    unsigned checked=0;
};
} // namespace Moho
