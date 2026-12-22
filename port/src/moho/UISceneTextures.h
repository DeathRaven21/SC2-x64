#pragma once
#include "PrefetchSet.h"
#include <functional>
#include <set>

namespace Moho {
struct ID3DDeviceResources;
struct ID3DTextureSheet;
namespace ui {
struct Element;

// Widgets are borrowed through Finalize or ClearPending. The later synchronous
// loads keep their sheets alive even after the asynchronous handles are gone.
class SceneTextures {
    using Sheet=std::shared_ptr<ID3DTextureSheet>;
    std::vector<std::string> names;                                            // 0x18f2574
    std::set<Element*> widgets;                                                // 0x18f2584
    std::set<Sheet,std::owner_less<Sheet>> sheets;                             // 0x18f2590
    CPrefetchSet pending;                                                      // 0x18f259c
public:
    bool collecting=false;                                                    // 0x18f2570
    void Queue(const std::string&);                                           // 0xb27d80
    void Queue(const std::string&,Element&);                                  // 0xb27d50
    void Preload(ID3DDeviceResources*);                                       // 0xb28020
    bool Ready() const;                                                       // 0xb28180
    void Load(ID3DDeviceResources*,const std::string&);                         // 0xb28260
    void Finalize(ID3DDeviceResources*,const std::function<void(Element&)>&);  // 0xb27da0
    void Release() { sheets.clear(); }                                        // 0xb281c0
    void ClearPending() { names.clear(); widgets.clear(); }                    // 0xb28200

    void Forget(Element& item) { widgets.erase(&item); }
    const auto& Names() const { return names; }
    const auto& Handles() const { return pending.mHandles; }
    std::size_t WidgetCount() const { return widgets.size(); }
    std::size_t SheetCount() const { return sheets.size(); }
};
// Load a widget's sheet now or request a refresh when collection ends.
void LoadSceneSheet(std::shared_ptr<ID3DTextureSheet>&,const std::string&,
                    Element&,ID3DDeviceResources*,SceneTextures*);
} // namespace ui
} // namespace Moho
