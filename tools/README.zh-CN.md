# 构建脚本与开发工具

**[English](README.md) | [ไทย](README.th.md) | 简体中文**

日常构建通常不需要手动运行本目录里的脚本。直接使用仓库根目录的 `build_tool.bat` 即可，菜单会处理常用的准备和打包步骤。

这份说明主要给需要了解菜单调用了哪些脚本、希望单独运行工具，或正在排查构建问题的人使用。

## 目录结构

| 目录 | 用途 |
|---|---|
| `tools/packaging/` | 构建菜单，以及生成 APK 和游戏数据 ZIP 的脚本。 |
| `tools/engine/` | 提取和检查 GTA:SA v2.10 运行库的工具。 |
| `tools/gamedata/` | 将所需游戏文件和 SA-MP 文件转换为可导入的游戏数据包。 |
| `tools/netcap/` | 查看和回放网络抓包的小工具。 |

自动化检查和测试位于 `tests/`，不在本目录中。

## Packaging 脚本

| 文件 | 用途 |
|---|---|
| `menu.py` | `build_tool.bat` 调用的双语菜单。负责环境检查、辅助配置 `local.properties`、记住 PC GTA:SA 路径，并启动所选任务。 |
| `build_bundled_apk.py` | 将选定的游戏数据嵌入 APK 的 Assets。Launcher 在首次启动时解压。 |
| `build_split.py` | 分别构建普通 APK 和游戏数据 ZIP，适合希望单独分发或更新应用与数据的情况。 |
| `pkgutil.py` | 共享内部模块，处理路径、JDK 检测、本地配置、测试签名和 Gradle 调用。不要直接把它当作入口脚本运行。 |

两个构建脚本都支持以下常用参数：

- `--edition lite|full|both` 选择要构建的游戏数据版本。
- `--rebuild` 强制重新生成游戏数据 ZIP。
- `--pc-samp <path>` 指定包含 SA-MP 0.3.7 文件的 PC GTA:SA 目录。不传时脚本会尝试查找常见安装位置。

默认输出目录：

```text
build/apk/          已完成的 APK
build/app/          Gradle 模块输出
build/gamedata/     游戏数据 ZIP 和缓存
build/bundled-apk/  Bundled APK 使用的临时 Assets
dist/               本地输入文件和构建配置
```

`dist/` 用于存放本机准备的文件，例如 `gtasa*.apk`、OBB、可选字体、自动生成的测试 Keystore 和菜单记住的 Packaging 配置。不要提交有版权限制的游戏文件或签名凭据。

## GTA:SA Runtime 工具

### `prepare_gtasa.py`

提取 Android 构建所需的运行库和少量 APK Assets。可以读取放在 `dist/` 中的 GTA:SA Android v2.10 安装包，也可以通过 `--from-adb` 从已连接的设备提取。

常用参数：

- `--apk` 手动指定一个或多个 APK 路径。
- `--from-adb` 通过 ADB 从已安装的游戏提取。
- `--libs-only` 只更新 Native Libraries，不重新处理其他 Assets。
- `--clean` 删除本地提取的专有文件。

部分修改版 v2.10 安装包带有 Fastman92 Patch，提取脚本也会处理这种情况。如果本机的 Runtime 文件较旧，请先重新提取，再进行构建。

### `gtasa_inspect.py`

用于离线检查已提取的 `libGTASA.so`，支持查找 Symbol、查看 PLT/GOT，并扫描交叉引用。它面向本地分析，不用于分发游戏二进制文件。

## 游戏数据构建器

`tools/gamedata/build_gamedata.py` 会生成 Launcher 可以导入的 ZIP，使用 GTA:SA Android v2.10 数据，以及本项目需要的 PC GTA:SA / SA-MP 0.3.7 文件。

示例：

```bash
python tools/gamedata/build_gamedata.py --pc-samp "/path/to/GTA San Andreas"
```

常用参数：

- `--keep-audio` 为 Full 版本保留流式音频。
- `--out` 指定输出位置。
- `--cjk-font` 指定中文字体。
- `--pc-samp` 指定 PC 游戏和 SA-MP 目录。

构建器需要 Python 3.10+ 和 `numpy`。

## Network Capture 工具

`tools/netcap/` 中的程序配合游戏内的 `/netcap` 抓包功能使用：

- `ncapdump.cpp` 读取抓包文件，并按 Packet 输出摘要。
- `ncapreplay.cpp` 离线回放抓包，用于检查 Protocol 解析逻辑。

这两个工具会与 `tests/native/` 中的 Native 测试项目一起构建，以便和当前的 `Net/Proto/` 代码保持一致。

## 构建产生的本地文件

构建过程中可能会生成提取后的游戏文件、ZIP、APK、签名密钥和本机配置。这些都是本地工作文件，不属于应提交的源码资源。向 `dist/` 或 `build/` 添加文件前，先检查 `.gitignore`。

完整构建步骤请从仓库根目录的 [README](../README.zh-CN.md) 开始。代码修改后的检查说明见 [tests/README.md](../tests/README.zh-CN.md)。

## 源码致谢

本工作版本继续基于 [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) 发布的 SA-MP Mobile 代码开发。项目来源和第三方组件致谢见仓库根目录的 [NOTICE](../NOTICE.zh-CN.md)。
