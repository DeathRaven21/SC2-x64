#pragma once
#include "SaveLoadFiles.h"
#include "SaveLoadMenu.h"

namespace Moho {
struct SaveLoadInput {
    SaveLoadMenu& menu;
    SaveLoadFiles& files;
    std::function<LuaObject()> scenario;
    std::function<void(const std::string&)> save,load,erase;
    std::function<bool(const std::string&)> canErase{};
    void UpdateErase() const;

    std::string Suggest() const;                                               // 0xc8f800
    std::string Key(bool existingOnly) const;                                  // 0xc8ffa0, 0xc90080
    void Save() const;                                                        // 0xc90170
    void Load() const;                                                        // 0xc904c0
    void Delete() const;                                                      // 0xc90550
    void Analog(const MauiEvent&) const;                                      // 0xc90b50
    void Button(const MauiEvent&) const;                                      // 0xc90c90
    bool Dispatch(SaveLoadAction,const MauiEvent&) const;                      // 0xc90850..0xc90a70
};
} // namespace Moho
