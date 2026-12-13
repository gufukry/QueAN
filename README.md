# VALORANT Mobile（无畏契约：源能行动）游戏安全研究

## 项目信息 / Project Info

| 项目 | 内容 |
| --- | --- |
| 游戏 | 无畏契约：源能行动（VALORANT Mobile，腾讯 / 拳头游戏） |
| 引擎 | Unreal Engine 4（UE4） |
| 平台 | Android（arm64-v8a，需 Root 环境） |
| 类型 | 游戏安全研究 / 反作弊与防御研究 |

本项目面向 **Android 平台的 UE4 手游《无畏契约：源能行动》**，围绕移动端 UE4 游戏的运行机制开展安全研究，重点关注作弊实现原理、检测思路与防御设计。

This repository is a security research project for the Android UE4 mobile game **VALORANT Mobile**. It focuses on the runtime mechanisms of mobile UE4 games, the principles behind cheating techniques, detection approaches, and defensive design.

## 研究范围 / Scope

- 无畏契约：源能行动（VALORANT Mobile）的安全研究
- Android 平台 UE4 游戏的运行时结构与数据流分析
- 作弊原理复现与检测 / 防御研究
- 反作弊检测与缓解策略研究
- 游戏安全研究笔记与实验记录
- 移动端 Root 环境下的安全边界研究

- Security research on VALORANT Mobile
- Runtime structure and data-flow analysis of Android UE4 games
- Cheat-principle reproduction and detection/defense research
- Anti-cheat detection and mitigation research
- Game security research notes and experiment records
- Security boundary research in rooted Android environments

## 仓库结构 / Repository Layout

- `app/`：Android 应用层（Kotlin / Compose），负责界面、配置与运行入口
- `app/src/main/titan-native/`：native 研究模块（C/C++），UE4 数据解析与渲染实验
- `app/src/main/cpp/`：JNI 与终端桥接
- `radar-broker/`：局域网数据转发实验服务
- `app/src/test/`：单元测试与 host 侧测试

- `app/`: Android application layer (Kotlin / Compose) for UI, configuration, and launch entry
- `app/src/main/titan-native/`: native research module (C/C++) for UE4 data parsing and rendering experiments
- `app/src/main/cpp/`: JNI and terminal bridge
- `radar-broker/`: LAN data-forwarding experiment service
- `app/src/test/`: unit tests and host-side tests

## 构建 / Build

本项目为 Android 工程，使用 Gradle 构建；native 模块通过 NDK 编译。构建前需要自行配置 Android SDK、NDK 与签名信息。

This is an Android project built with Gradle; the native module is compiled with the NDK. You must provide your own Android SDK, NDK, and signing configuration before building.

## 免责声明 / Disclaimer

**本项目为独立的第三方安全研究项目，与腾讯、拳头游戏（Riot Games）及其关联公司无任何隶属、合作、赞助或授权关系。** 文中出现的游戏名称、商标、图标及其他素材，其版权与商标权均归各自权利人所有，此处仅作描述性、研究性引用。

本项目仅用于**游戏安全研究、教育与反作弊防御设计**，研究对象为《无畏契约：源能行动》（VALORANT Mobile）Android 客户端及其 Unreal Engine 4 运行机制。仓库内容为原理性分析、实验记录与检测/防御思路，**不提供、不分发、不托管任何可直接运行的外挂、辅助、注入器、修改器、绕过检测工具或相关付费服务**。

**仅限合法的安全研究使用，严禁任何非法用途。**

- 严禁将本仓库内容用于任何非法目的或违反游戏服务条款的行为。
- 严禁制作、传播、销售或使用外挂、注入器、修改器、绕过检测工具等。
- 严禁在在线对局中作弊、攻击、破坏游戏或其他系统，或影响其他玩家的正常体验。
- 严禁将本仓库内容用于商业用途、代练代打、账号交易或任何盈利行为。
- 所有实验仅限本地、已获授权且受控的测试环境，且仅限自有设备与账号。
- 使用者须自行遵守所在司法管辖区的法律法规及游戏 / 软件服务条款。
- 使用者对其一切行为及其后果承担全部责任。

This is an **independent third-party security research project and is not affiliated with, endorsed by, sponsored by, or authorized by Tencent, Riot Games, or any of their affiliates.** All game names, trademarks, icons, and other assets remain the property of their respective owners and are referenced here only for descriptive, research purposes.

This repository is intended **strictly for game security research, education, and anti-cheat defensive design**, focusing on the Android client of **VALORANT Mobile** and its Unreal Engine 4 runtime. The content consists of principle-level analysis, experiment notes, and detection/defense ideas. **It does not provide, distribute, or host any ready-to-run cheats, assistants, injectors, modders, detection-bypass tools, or related paid services.**

**For lawful security research only. Illegal use is strictly prohibited.**

- Any illegal use, or any use that violates game Terms of Service, is strictly prohibited.
- Creating, distributing, selling, or using cheats, injectors, modders, or detection-bypass tools is strictly prohibited.
- Cheating in, attacking, or disrupting online games or other systems, or harming other players' experience, is strictly prohibited.
- Commercial use, boosting, account trading, or any profit-making use of this repository is strictly prohibited.
- All experiments must be conducted only in local, authorized, and controlled test environments, using devices and accounts you own.
- Users must comply with all applicable laws, regulations, and game/software Terms of Service.
- Users bear full responsibility for their own actions and any consequences thereof.

## 责任限制 / Limitation of Liability

本仓库内容按“现状”（AS IS）提供，不附带任何明示或默示的担保，包括但不限于适销性、特定用途适用性、准确性、完整性、合法性及非侵权担保。作者不保证任何内容适用于特定目的或符合任何司法管辖区的要求。

在适用法律允许的最大范围内，对于因使用或无法使用本仓库内容而产生的任何直接、间接、附带、特殊、惩罚性或后果性损害（包括但不限于法律责任、账号封禁、数据丢失、设备损坏、利润损失、法律费用或第三方索赔），作者概不负责。

**任何使用行为均属使用者个人行为，与作者无关。使用者应自行承担因不当使用本仓库内容而产生的一切法律责任与后果。**

若权利人认为本仓库中的任何内容侵犯其合法权益，请通过 GitHub Issue 与作者联系；作者将在核实后及时删除、修改或下架相关内容。本仓库内容可能随时变更或删除，且不构成任何形式的法律建议。

The content of this repository is provided **"as is", without warranty of any kind, express or implied**, including but not limited to the warranties of merchantability, fitness for a particular purpose, accuracy, completeness, legality, and non-infringement. The author does not warrant that any content is suitable for any particular purpose or compliant with the laws of any jurisdiction.

To the maximum extent permitted by applicable law, the author shall not be liable for any direct, indirect, incidental, special, punitive, or consequential damages arising from the use of or inability to use the content of this repository, including but not limited to legal liability, account bans, data loss, device damage, loss of profits, legal fees, or third-party claims.

**Any use of this repository is the sole responsibility of the user and unrelated to the author. The user shall bear all legal responsibilities and consequences arising from any misuse of this repository.**

If any rights holder believes that content in this repository infringes their lawful rights, please contact the author via a GitHub Issue. The author will promptly remove, modify, or take down the relevant content after verification. The content of this repository may change or be removed at any time and does not constitute legal advice of any kind.

## 贡献 / Contributions

本项目仅接受与**检测、防御、反作弊设计**相关的讨论与提交。

Contributions are welcome only for topics related to **detection, defense, and anti-cheat design**.
