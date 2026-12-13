#include "id_catalog.h"

namespace codv::id_catalog {
namespace {

struct IdNameEntry {
    int id;
    const char* name;
    uint8_t protocol_id;
};

constexpr IdNameEntry kWeaponNames[] = {
    {10101, "标配", 2},
    {10102, "短炮", 3},
    {10103, "狂怒", 4},
    {10104, "鬼魅", 5},
    {10105, "正义", 6},
    {10107, "正义", 6},
    {10109, "追猎", 7},
    {10201, "蜂刺", 8},
    {10202, "骇灵", 9},
    {10301, "雄鹿", 10},
    {10302, "判官", 11},
    {10401, "燎犬", 12},
    {10402, "戊卫", 13},
    {10403, "幻影", 14},
    {10404, "狂徒", 15},
    {10501, "飞将", 16},
    {10502, "冥驹", 18},
    {10503, "大招", 21},
    {10504, "莽侠", 17},
    {10601, "战神", 19},
    {10602, "奥丁", 20},
    {10901, "小刀", 1},
    {10902, "小刀", 1},
    {10905, "小刀", 1},
};

// 显示名取版本 heroID 表；1.25 新增 3028/3028001 禁灭。
// 短号(3001..3027, = 长号 /1000)不在权威表里, 是历史上实测读到过的另一种编号,
// 保留并跟随长号同名。protocol_id 是雷达接收端 heroIdLookup 的下标, 与显示名
// 无关, 权威表也不含这一列 —— 不要跟着改。
constexpr IdNameEntry kHeroNames[] = {
    {3001, "捷风", 2},
    {3001001, "捷风", 2},
    {3002, "贤者", 3},
    {3002003, "贤者", 3},
    {3003, "不死鸟", 4},
    {3003001, "不死鸟", 4},
    {3004, "芮娜", 5},
    {3004001, "芮娜", 5},
    {3005, "猎枭", 6},
    {3005001, "猎枭", 6},
    {3006, "蝰蛇", 7},
    {3006001, "蝰蛇", 7},
    {3007, "雷兹", 8},
    {3007001, "雷兹", 8},
    {3008, "零", 9},
    {3008003, "零", 9},
    {3009, "铁壁", 10},
    {3009003, "铁壁", 10},
    {3010, "斯凯", 11},
    {3010003, "斯凯", 11},
    {3011, "奇乐", 12},
    {3011001, "奇乐", 12},
    {3012, "炼狱", 13},
    {3012001, "炼狱", 13},
    {3013, "幽影", 14},
    {3013001, "幽影", 14},
    {3014, "夜露", 15},
    {3014001, "夜露", 15},
    {3015, "星礈", 16},
    {3015001, "星礈", 16},
    {3016, "KO", 17},
    {3016001, "KO", 17},
    {3017, "尚博勒", 18},
    {3017001, "尚博勒", 18},
    {3018, "霓虹", 19},
    {3018001, "霓虹", 19},
    {3019, "黑梦", 20},
    {3019001, "黑梦", 20},
    {3020, "盖可", 21},
    {3020001, "盖可", 21},
    // 1.24.0 起 3021/3021001 归新人物海神(portrait Mage_PC_C)。此前这两个号被当成
    // 钢锁的长号——那只是"Zenith 表里短号是 3022、没有 3021 槽位"的推测,1.24 偏移表
    // 明确 3021001 是新人物。钢锁只保留自己的 3022/3022001。
    {3021, "海神", 28},
    {3021001, "海神", 28},
    {3022, "钢锁", 22},
    {3022001, "钢锁", 22},
    {3023, "壹决", 23},
    {3023001, "壹决", 23},
    {3024, "暮蝶", 24},
    {3024001, "暮蝶", 24},
    {3025, "维斯", 25},
    {3025001, "维斯", 25},
    {3026, "钛狐", 26},
    {3026001, "钛狐", 26},
    {3027, "幻棱", 27},
    {3027001, "幻棱", 27},
    {3028, "禁灭", 29},
    {3028001, "禁灭", 29},
    {3029001, "未知人物", 0},
    {3030001, "未知人物", 0},
    {3100001, "贤者", 3},
    {3101001, "幻棱", 27},
    {3201, "机器人", 1},
};

const char* LookupName(const IdNameEntry* entries, int count, int id) {
    for (int i = 0; i < count; ++i) {
        if (entries[i].id == id) {
            return entries[i].name;
        }
    }
    return nullptr;
}

uint8_t LookupProtocolId(const IdNameEntry* entries, int count, int id, int short_id_max) {
    if (id >= 0 && id <= short_id_max) {
        return static_cast<uint8_t>(id);
    }
    for (int i = 0; i < count; ++i) {
        if (entries[i].id == id) {
            return entries[i].protocol_id;
        }
    }
    return 0;
}

} // namespace

const char* LookupWeaponDisplayName(int id) {
    return LookupName(kWeaponNames, static_cast<int>(sizeof(kWeaponNames) / sizeof(kWeaponNames[0])), id);
}

const char* LookupHeroDisplayName(int id) {
    return LookupName(kHeroNames, static_cast<int>(sizeof(kHeroNames) / sizeof(kHeroNames[0])), id);
}

bool IsNeonHeroId(int id) {
    return id == 3018 || id == 3018001;
}

bool IsJettHeroId(int id) {
    return id == 3001 || id == 3001001;
}

bool IsYoruHeroId(int id) {
    return id == 3014 || id == 3014001;
}

bool IsIsoHeroId(int id) {
    return id == 3023 || id == 3023001;
}

uint8_t LookupWeaponProtocolId(int id) {
    return LookupProtocolId(
        kWeaponNames, static_cast<int>(sizeof(kWeaponNames) / sizeof(kWeaponNames[0])), id, 21);
}

uint8_t LookupHeroProtocolId(int id) {
    return LookupProtocolId(
        kHeroNames, static_cast<int>(sizeof(kHeroNames) / sizeof(kHeroNames[0])), id, 29);
}

} // namespace codv::id_catalog
