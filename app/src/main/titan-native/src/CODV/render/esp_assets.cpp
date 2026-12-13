#include "esp_assets.h"

#include "../game/item_catalog.h"
#include "AndroidImgui.h"

#include <cstdlib>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <unordered_set>
#include <vector>

extern std::unique_ptr<AndroidImgui> graphics;

namespace titan::codv {
namespace {

struct WeaponIconEntry {
    int weapon_id;
    const char* label;
};

struct HeroAvatarEntry {
    int hero_id;
    const char* label;
};

constexpr WeaponIconEntry kWeaponIconEntries[] = {
    {10101, "Classic"}, {10102, "Shorty"},  {10103, "Frenzy"},  {10104, "Ghost"},
    {10105, "Sheriff"}, {10107, "Sheriff"}, {10109, "Sheriff"}, {10201, "Stinger"}, {10202, "Spectre"}, {10301, "Bucky"},
    {10302, "Judge"},   {10401, "Bulldog"}, {10402, "Guardian"}, {10403, "Phantom"},
    {10404, "Vandal"},  {10501, "Marshal"}, {10502, "Operator"}, {10504, "Outlaw"},
    {10601, "Ares"},    {10602, "Odin"},     {10901, "Knife"},
    {10902, "Melee"},
};

// hero_id 同时覆盖短号与长号；1.25 新增禁灭 3028/3028001。
// 海神: 1.24 新人物, 3021 / 3021001 → Mage_PC_C
// 钢锁: IDA Zenith agent 表确认短号 3022, 长号 3022001(3021001 已归海神)
// 幻棱: 3027 / 3027001 / 3101001 → Terra_PC_C
// 机器人: 3201 → TrainingBot_PC_C
constexpr HeroAvatarEntry kHeroAvatarEntries[] = {
    // short ids
    {3001, "Wushu_PC_C"},           {3002, "Thorne_PC_C"},          {3003, "Phoenix_PC_C"},
    {3004, "Vampire_PC_C"},         {3005, "Hunter_PC_C"},          {3006, "Pandemic_PC_C"},
    {3007, "Clay_PC_C"},            {3008, "Gumshoe_PC_C"},         {3009, "Breach_PC_C"},
    {3010, "Guide_PC_C"},           {3011, "Killjoy_PC_C"},         {3012, "Sarge_PC_C"},
    {3013, "Wraith_PC_C"},          {3014, "Stealth_PC_C"},         {3015, "Rift_PC_C"},
    {3016, "Grenadier_PC_C"},       {3017, "Deadeye_PC_C"},         {3018, "Sprinter_PC_C"},
    {3019, "BountyHunter_PC_C"},    {3020, "AggroBot_PC_C"},
    {3021, "Mage_PC_C"},            {3022, "Cable_PC_C"},           // 3021 海神(1.24 新人物); 钢锁短号 3022
    {3023, "Sequoia_PC_C"},         {3024, "Smonk_PC_C"},           {3025, "NOX_PC_C"},
    {3026, "Cashew_PC_C"},          {3027, "Terra_PC_C"},           // 幻棱
    {3028, "Veto_PC_C"},            // 禁灭
    {3201, "TrainingBot_PC_C"},     // 训练机器人
    // long ids
    {3001001, "Wushu_PC_C"},        {3002003, "Thorne_PC_C"},       {3003001, "Phoenix_PC_C"},
    {3004001, "Vampire_PC_C"},      {3005001, "Hunter_PC_C"},       {3006001, "Pandemic_PC_C"},
    {3007001, "Clay_PC_C"},         {3008003, "Gumshoe_PC_C"},      {3009003, "Breach_PC_C"},
    {3010003, "Guide_PC_C"},        {3011001, "Killjoy_PC_C"},      {3012001, "Sarge_PC_C"},
    {3013001, "Wraith_PC_C"},       {3014001, "Stealth_PC_C"},      {3015001, "Rift_PC_C"},
    {3016001, "Grenadier_PC_C"},    {3017001, "Deadeye_PC_C"},      {3018001, "Sprinter_PC_C"},
    {3019001, "BountyHunter_PC_C"}, {3020001, "AggroBot_PC_C"},
    {3021001, "Mage_PC_C"},         {3022001, "Cable_PC_C"},        // 海神长号 + 钢锁长号
    {3023001, "Sequoia_PC_C"},      {3024001, "Smonk_PC_C"},        {3025001, "NOX_PC_C"},
    {3026001, "Cashew_PC_C"},       {3027001, "Terra_PC_C"},        // 幻棱
    {3028001, "Veto_PC_C"},         // 禁灭
    {3029001, "Pine_PC_C"},         {3030001, "Iris_PC_C"},
    // 3100001 是贤者(与 id_catalog 一致)。这里曾错标成 Mage_PC_C —— 那时 Mage 这张
    // 图还没主人, 被临时挂在一个空号上; 1.24 确认 Mage 是海神 3021001 后已归位。
    {3100001, "Thorne_PC_C"},       {3101001, "Terra_PC_C"},        // 贤者备用 / 幻棱备用
};

class AssetState {
public:
    const EspTextureAsset* GetWeaponIcon(int weapon_id) {
        std::lock_guard<std::mutex> lock(mu_);
        auto it = weapon_icons_.find(weapon_id);
        if (it != weapon_icons_.end()) {
            TouchRecordLocked(it->second);
            return &it->second.asset;
        }
        return LoadWeaponIcon(weapon_id);
    }

    const EspTextureAsset* GetHeroAvatar(int hero_id) {
        std::lock_guard<std::mutex> lock(mu_);
        auto it = hero_avatars_.find(hero_id);
        if (it != hero_avatars_.end()) {
            TouchRecordLocked(it->second);
            return &it->second.asset;
        }
        return LoadHeroAvatar(hero_id);
    }

    void BeginFrame() {
        std::lock_guard<std::mutex> lock(mu_);
        ++frame_index_;
        // 空闲淘汰(300 帧没画就删)已删除。它每次命中都走
        // DeleteTexture -> VulkanGraphics::RemoveTexture -> vkDeviceWaitIdle,
        // 也就是在渲染线程上把整条 GPU 管线抽干;而敌人死亡/出视野/换枪
        // 会不停触发,回到视野又要 stbi 解一张 384x384 PNG + 再一次
        // vkDeviceWaitIdle 传上去 —— 一个纯粹的加载/淘汰抖动循环。
        // 纹理总量是硬上界的:路径只可能来自 50 个固定 label 各一条,
        // 最坏 50 x 384x384x4 ≈ 29MB,一局实际约 20 张。不值得为此每帧
        // 冒一次管线停顿。真正的释放走 InvalidateRendererAssets(渲染器重建)。
        EnforceTextureBudgetLocked();
    }

    void InvalidateRendererAssets() {
        std::lock_guard<std::mutex> lock(mu_);
        DeleteCachedTexturesLocked();
        texture_cache_.clear();
        weapon_icons_.clear();
        hero_avatars_.clear();
    }

private:
    struct CachedTexture {
        EspTextureAsset asset;
        uint64_t last_used_frame = 0;
    };

    struct AssetRecord {
        EspTextureAsset asset;
        std::string path;
    };

    // 50 个 label 每个最多一条路径,64 是留了余量的纯安全网上界。
    static constexpr size_t kMaxLiveTextures = 64;

    static bool FileExists(const std::string& path) {
        struct stat st {};
        return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
    }

    static std::vector<std::string> BuildRoots(const char* env_name,
                                               const char* staged_root,
                                               const char* legacy_root,
                                               const char* repo_relative_root) {
        std::vector<std::string> roots;
        const char* env = std::getenv(env_name);
        if (env && *env) {
            roots.emplace_back(env);
        }
        roots.emplace_back(staged_root);
        roots.emplace_back(legacy_root);
        roots.emplace_back(repo_relative_root);
        return roots;
    }

    AssetRecord LoadTextureFile(const std::string& path) {
        AssetRecord record;
        if (!graphics || !FileExists(path)) {
            return record;
        }
        auto cached = texture_cache_.find(path);
        if (cached != texture_cache_.end()) {
            cached->second.last_used_frame = frame_index_;
            record.asset = cached->second.asset;
            record.path = path;
            return record;
        }
        TextureInfo tex = graphics->LoadTextureFromFile(path.c_str());
        if (tex.DS != 0 && tex.w > 0 && tex.h > 0) {
            EspTextureAsset asset;
            asset.texture_id = tex.DS;
            asset.width = static_cast<float>(tex.w);
            asset.height = static_cast<float>(tex.h);
            asset.texture_handle = tex.handle;
            texture_cache_.emplace(path, CachedTexture{asset, frame_index_});
            record.asset = asset;
            record.path = path;
        }
        return record;
    }

    static const WeaponIconEntry* FindWeaponIconEntry(int weapon_id) {
        for (const auto& entry : kWeaponIconEntries) {
            if (entry.weapon_id == weapon_id) {
                return &entry;
            }
        }
        return nullptr;
    }

    static const HeroAvatarEntry* FindHeroAvatarEntryExact(int hero_id) {
        for (const auto& entry : kHeroAvatarEntries) {
            if (entry.hero_id == hero_id) {
                return &entry;
            }
        }
        return nullptr;
    }

    // 精确匹配优先;长号(如 3027001)未命中时回退到短号(3027)。
    // 钢锁的短号(3022)与长号(3022001)都直接在表里,不依赖 /1000 推导;
    // 3021/3021001 这对号段自 1.24 起属于海神。
    static const HeroAvatarEntry* FindHeroAvatarEntry(int hero_id) {
        if (hero_id <= 0) {
            return nullptr;
        }
        if (const HeroAvatarEntry* exact = FindHeroAvatarEntryExact(hero_id)) {
            return exact;
        }
        // 3001001 / 3002003 / 3027001 → 3001 / 3002 / 3027
        if (hero_id >= 3001000 && hero_id <= 3999999) {
            const int short_id = hero_id / 1000;
            if (const HeroAvatarEntry* by_short = FindHeroAvatarEntryExact(short_id)) {
                return by_short;
            }
        }
        return nullptr;
    }

    AssetRecord TryLoadWithExts(const std::vector<std::string>& roots,
                                const char* label,
                                const std::vector<const char*>& exts) {
        for (const auto& root : roots) {
            for (const char* ext : exts) {
                std::string path = root;
                if (!path.empty() && path.back() != '/' && path.back() != '\\') {
                    path += '/';
                }
                path += label;
                path += '.';
                path += ext;
                AssetRecord record = LoadTextureFile(path);
                if (record.asset.valid()) {
                    return record;
                }
            }
        }
        return {};
    }

    void DeleteCachedTexturesLocked() {
        if (!graphics) {
            return;
        }
        std::unordered_set<BaseTexData*> released;
        for (auto& [_, cached] : texture_cache_) {
            if (cached.asset.texture_handle != nullptr &&
                released.insert(cached.asset.texture_handle).second) {
                graphics->DeleteTexture(cached.asset.texture_handle);
                cached.asset.texture_handle = nullptr;
            }
        }
    }

    void TouchRecordLocked(AssetRecord& record) {
        if (!record.asset.valid() || record.path.empty()) {
            return;
        }
        auto cached = texture_cache_.find(record.path);
        if (cached == texture_cache_.end()) {
            record = {};
            return;
        }
        cached->second.last_used_frame = frame_index_;
        record.asset = cached->second.asset;
    }

    const EspTextureAsset* LoadWeaponIcon(int weapon_id) {
        const WeaponIconEntry* entry = FindWeaponIconEntry(weapon_id);
        if (!entry) {
            auto inserted = weapon_icons_.emplace(weapon_id, AssetRecord{});
            return &inserted.first->second.asset;
        }
        const auto roots = BuildRoots(
            "TITAN_CODV_WEAPON_ICON_DIR",
            "/data/local/tmp/duobaan/assets/codv/weapon_icons",
            "/data/adb/.sfcfg/assets/codv/weapon_icons",
            "assets/codv/weapon_icons");
        const std::vector<const char*> exts = {"png"};
        AssetRecord record = TryLoadWithExts(roots, entry->label, exts);
        auto inserted = weapon_icons_.emplace(weapon_id, record);
        return &inserted.first->second.asset;
    }

    const EspTextureAsset* LoadHeroAvatar(int hero_id) {
        // 负缓存:hero_id 不在表里时也插一条 invalid entry,避免每帧重复查表。
        const HeroAvatarEntry* entry = FindHeroAvatarEntry(hero_id);
        if (!entry) {
            auto inserted = hero_avatars_.emplace(hero_id, AssetRecord{});
            return &inserted.first->second.asset;
        }
        const auto roots = BuildRoots(
            "TITAN_CODV_HERO_AVATAR_DIR",
            "/data/local/tmp/duobaan/assets/codv/hero_avatars",
            "/data/adb/.sfcfg/assets/codv/hero_avatars",
            "assets/codv/hero_avatars");
        const std::vector<const char*> exts = {"png", "jpg", "jpeg", "bmp", "gif"};
        AssetRecord record = TryLoadWithExts(roots, entry->label, exts);
        // 即使 asset.valid()==false 也缓存,避免每帧重复 stat 试探;新 asset 由 InvalidateRendererAssets 清缓存重试。
        auto inserted = hero_avatars_.emplace(hero_id, record);
        return &inserted.first->second.asset;
    }

    void RemoveTextureRefsLocked(const std::string& path) {
        for (auto it = weapon_icons_.begin(); it != weapon_icons_.end(); ) {
            if (it->second.path == path) {
                it = weapon_icons_.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = hero_avatars_.begin(); it != hero_avatars_.end(); ) {
            if (it->second.path == path) {
                it = hero_avatars_.erase(it);
            } else {
                ++it;
            }
        }
    }

    std::map<std::string, CachedTexture>::iterator EvictTextureLocked(
        std::map<std::string, CachedTexture>::iterator it) {
        if (graphics && it->second.asset.texture_handle != nullptr) {
            graphics->DeleteTexture(it->second.asset.texture_handle);
            it->second.asset.texture_handle = nullptr;
        }
        RemoveTextureRefsLocked(it->first);
        return texture_cache_.erase(it);
    }

    // 只保留总量上界这道安全网。kMaxLiveTextures 已抬到 64 > 50 个可能的
    // label,正常对局永远不触发;它存在只是防止路径集合意外变大时无限增长。
    void EnforceTextureBudgetLocked() {
        if (!graphics || texture_cache_.size() <= kMaxLiveTextures) {
            return;
        }
        while (texture_cache_.size() > kMaxLiveTextures) {
            auto oldest = texture_cache_.end();
            for (auto it = texture_cache_.begin(); it != texture_cache_.end(); ++it) {
                if (it->second.last_used_frame + 1 >= frame_index_) {
                    continue;
                }
                if (oldest == texture_cache_.end() ||
                    it->second.last_used_frame < oldest->second.last_used_frame) {
                    oldest = it;
                }
            }
            if (oldest == texture_cache_.end()) {
                break;
            }
            EvictTextureLocked(oldest);
        }
    }

    std::mutex mu_;
    uint64_t frame_index_ = 0;
    std::map<std::string, CachedTexture> texture_cache_;
    std::map<int, AssetRecord> weapon_icons_;
    std::map<int, AssetRecord> hero_avatars_;
};

AssetState& State() {
    static AssetState state;
    return state;
}

} // namespace

EspAssetManager& EspAssetManager::instance() {
    static EspAssetManager manager;
    return manager;
}

const EspTextureAsset* EspAssetManager::GetWeaponIcon(int weapon_id) {
    return State().GetWeaponIcon(weapon_id);
}

const EspTextureAsset* EspAssetManager::GetHeroAvatar(int hero_id) {
    return State().GetHeroAvatar(hero_id);
}

const char* EspAssetManager::GetWeaponName(int weapon_id) const {
    return WeaponNameFromId(weapon_id);
}

void EspAssetManager::BeginFrame() {
    State().BeginFrame();
}

void EspAssetManager::InvalidateRendererAssets() {
    State().InvalidateRendererAssets();
}

} // namespace titan::codv
