#pragma once

#include <cstdint>

struct BaseTexData;

namespace titan::codv {

struct EspTextureAsset {
    uint64_t texture_id = 0;
    float width = 0.f;
    float height = 0.f;
    BaseTexData* texture_handle = nullptr;

    bool valid() const { return texture_id != 0 && width > 0.f && height > 0.f; }
};

class EspAssetManager {
public:
    static EspAssetManager& instance();

    const EspTextureAsset* GetWeaponIcon(int weapon_id);
    const EspTextureAsset* GetHeroAvatar(int hero_id);
    const char* GetWeaponName(int weapon_id) const;
    void BeginFrame();
    void InvalidateRendererAssets();

private:
    EspAssetManager() = default;
};

} // namespace titan::codv
