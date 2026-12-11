# SA-MP Mobile

**[English](README.md) | [ไทย](README.th.md) | 简体中文**

SA-MP Mobile 是一款 Android 联机客户端，可使用 **GTA: San Andreas Android v2.10** 连接 SA-MP 和 open.mp 服务器。Android 应用负责启动器及系统集成，游戏内的工作由 C++ 原生库 `libSAMPMOBILE.so` 处理。项目支持 `arm64-v8a` 和 `armeabi-v7a` 两种 ABI。

**源码来源：** 本工作版本基于 [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) 发布的 SA-MP Mobile 代码继续开发。项目历史及原有文件声明中还保留了对 [Alyn SA-MP Mobile](https://github.com/Fiki-io/Alyn-Samp-Mobile) 的致谢。来源和法律说明见 [NOTICE](NOTICE.zh-CN.md)。

## 仓库里有什么

项目主要分为 Android Launcher 和 Native C++ 两部分。Launcher 负责安装、设置、服务器列表、游戏文件和 Mod 管理；Native 侧负责 SA-MP 连接与协议、游戏引擎接入、渲染、触屏操作、语音以及其他游戏内功能。

涉及联机行为的部分会尽量与 PC 版 SA-MP / open.mp 保持一致。尤其是同步数据、数据包格式、战斗判定和载具状态，修改前应先对照 PC 端行为或相应的上游实现。不要只为了适配手机就直接改动协议，否则可能影响服务器兼容性。

仓库只提供源代码和开源依赖，**不包含 Rockstar 的游戏二进制文件、完整游戏数据或商业字体**。这些文件需要由有权使用该游戏的用户自行准备。

## 构建项目

日常构建建议从仓库根目录的 **`build_tool.bat`** 开始。运行后会打开中英双语菜单，提供以下操作：

1. **Bundled APK** — 将选定的游戏数据一并打进 APK。
2. **Plain APK** — 构建不内置游戏数据的 APK。
3. **Game-data ZIP** — 生成供手机端导入的游戏数据 ZIP。
4. **Extract GTA:SA runtime** — 提取构建所需的本地游戏运行库。

### 首次构建前的准备

把所需文件放在仓库根目录的 `dist/` 文件夹：

- **GTA:SA Android v2.10 APK**：文件名必须以 `gtasa` 开头。如果手头有 32 位和 64 位两个安装包，可以一起放入。
- 游戏数据 `.obb` 文件（`main` 和 `patch`），或者包含完整游戏数据的大 APK。构建游戏数据包时需要这些文件。
- 可选：开源中文字体，支持 `.ttf`、`.ttc`、`.otf`，文件名中包含 `font` 即可。

构建菜单可以检测 Android SDK，并在需要时生成 `local.properties`。如果没有自动找到 PC 版 GTA:SA / SA-MP 0.3.7 的安装目录，菜单会提示输入路径。

首次使用时先选择 **第 4 项**提取运行库。之后再按需要选择构建任务。生成文件位于：

- `build/apk/` — APK 文件。
- `build/gamedata/` — 游戏数据 ZIP。

### 构建环境

| 工具 | 项目使用版本 | 说明 |
|---|---:|---|
| JDK | 17–21 | 推荐 JDK 21；Gradle 8.13 不支持 JDK 25 及以上版本。 |
| Android SDK | API 35 | 需要 Platform 35 和 Build-Tools 35。 |
| Android NDK | 25.1.8937393 | 已固定在 `app/build.gradle` 中。 |
| CMake | 3.22.1 | 可通过 Android Studio SDK Manager 安装。 |
| Gradle | 8.13 | 仓库已包含 Gradle Wrapper。 |
| Python | 3.10+ | 用于运行 `tools/` 中的脚本；游戏数据构建脚本还需要 `numpy`。 |

若要直接构建 Debug 版本，请先将 `JAVA_HOME` 指向受支持的 JDK，然后运行：

```powershell
.\gradlew.bat assembleDebug
```

日常构建仍建议使用菜单，因为它会处理项目需要的准备步骤。

## APK 与游戏数据的两种打包方式

| 方式 | 安装内容 | 大致体积 | 适用场景 |
|---|---|---:|---|
| Bundled | 一个 APK，首次启动时解压游戏数据 | Lite：530 MB；Full：1.6 GB | 安装步骤少，不用手动导入 ZIP。 |
| Split | 普通 APK + 在 Launcher 中导入的游戏数据 ZIP | APK：60 MB；ZIP：1.0–2.1 GB | 希望分别更新应用和游戏数据。 |

Lite 版本不包含流式音频，Full 版本包含完整音频。按项目默认配置，两种版本使用相同的包名和签名身份，可以相互覆盖安装。安装及解压期间请预留足够空间；Full 版本建议至少预留约 4 GB。

本地构建使用的测试签名文件为 `dist/friends.jks`，首次构建时会自动生成。以后还要覆盖安装测试版本的话，请保留这个文件。

## 在手机上导入游戏数据

使用 Split 构建时，把 `gamedata-lite.zip` 或 `gamedata-full.zip` 复制到手机。打开 Launcher，进入 **Settings → File Verification → Local Import**，再选择 ZIP 文件。

Launcher 会将文件解压到应用自己的私有目录，并保留原有的 `settings.json` 和服务器列表。不需要手动向 `Android/data/` 复制文件。进入服务器时如果发现缺少游戏数据，提示窗口里也有导入入口。

## 测试与检查

大部分检查不需要连接手机即可运行：

```powershell
python tests/check.py
python tests/check.py --full
python tests/check.py --release
```

第一条命令用于日常快速检查；`--full` 还会运行 Native C++ 和 JVM 测试；`--release` 会进一步运行 Android Lint，并检查 Release 所需的本地游戏文件和 APK。各阶段的检查内容见 [tests/README.md](tests/README.md)。

构建脚本和内部工具的说明见 [tools/README.md](tools/README.md)。

## 兼容性提醒

- 请使用 **GTA:SA Android v2.10**。v2.11 及更新版本的内存布局与本客户端不兼容。
- Android Packaging 和 Memory Tagging 相关设置会影响 AML / MonetLoader 及游戏进程。除非已经完成测试，否则不要随意修改。
- 如果提取的 `libGTASA.so` 早于 2026-11-23 的修复，请重新提取并构建，再在 x86 模拟器上测试。
- 不要提交提取出的游戏文件、签名密钥、本机 SDK 路径或签名密码。

## 来源、致谢与许可

项目代码以 **GNU GPL v3.0** 发布。修改或分享源码时，请保留原有作者声明并附上许可证。第三方组件有各自的许可要求，详见 [Third-party notices](third_party/licenses/THIRD_PARTY_NOTICES.zh-CN.md)。

本工作版本保留以下来源记录：

- [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) — 本次继续开发所使用的 SA-MP Mobile 源码。
- [Alyn SA-MP Mobile](https://github.com/Fiki-io/Alyn-Samp-Mobile) — 项目历史中注明的早期上游项目。

GTA: San Andreas 及其游戏数据归相应权利人所有。本项目与 Rockstar Games、Take-Two Interactive 或 SA-MP 团队没有隶属或授权关系。请勿公开发布包含专有游戏文件的 APK 或 ZIP。重新分发前请阅读 [NOTICE](NOTICE.zh-CN.md)。
