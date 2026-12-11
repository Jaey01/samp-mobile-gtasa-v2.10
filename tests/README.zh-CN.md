# 项目检查与测试

**[English](README.md) | [ไทย](README.th.md) | 简体中文**

本目录用于检查那些可以从项目本身明确验证的内容，例如构建配置、Android 平台要求、Native 二进制信息，以及直接运行项目代码的测试。这里不会把对某个功能实现方式的猜测写成固定规则，因为代码演进后，这类规则很容易失效。

## 使用统一入口运行测试

请在仓库根目录执行：

```powershell
# 日常快速检查
python tests/check.py

# 运行完整测试集
python tests/check.py --full

# 发布前的严格检查
python tests/check.py --release
```

也可以只运行某一个阶段：

```powershell
python tests/check.py --stage compliance
python tests/check.py --stage platform
python tests/check.py --stage abi
python tests/check.py --stage apk
python tests/check.py --stage native
python tests/check.py --stage jvm
python tests/check.py --stage lint
```

第一条命令适合日常开发。Full 和 Release 会执行更多编译与测试步骤，因此耗时会更长。

## 每个阶段检查什么

| 阶段 | 文件 | 检查内容 |
|---|---|---|
| 1 — 合规 | `checks/compliance.py` | 必需的 License / Notice 文件、禁止提交的游戏资源和商业字体、Git 忽略规则、意外提交的密钥或本机路径，以及 `gradlew` 的换行格式。 |
| 2 — Android 平台 | `checks/platform.py` | 两种 ABI、固定的 NDK 版本、Native 打包设置、Manifest 要求、游戏数据索引和 MonetLoader 包。 |
| 3 — Native ABI | `checks/binary_abi.py` | 两种 ABI 的 ELF 架构、`Symbols.def` 中的全部 537 个符号、JNI 导出、是否存在 `TEXTREL`、`DT_NEEDED` 依赖，以及面向新版本 Android 的 16 KB 页面布局信息。 |
| 4 — APK | `checks/apk_verify.py` | APK 内容和 Native 库、通过 `aapt2` 检查编译后的 Manifest、通过 `zipalign` 检查 ZIP 对齐，以及通过 `apksigner` 验证签名。 |
| 5 — 测试与 Lint | `checks/runners.py` | Native C++ 测试、Gradle JVM 单元测试，以及按需运行的 Android Lint。 |

每项检查实际调用的命令和工具都写在对应的 Python 文件中。需要确认具体检查逻辑时，请以代码为准。

## Native 和 JVM 测试

Native 测试位于 `tests/native/`，通过 CMake、Ninja 和 CTest 在开发主机上构建运行，不会打进 Android APK。当前测试涉及 BitStream 和 Protocol、Packet 记录与回放、客户端核心逻辑，以及部分与 open.mp 参考源码的行为对照。

在 WSL 或 Linux 中可以直接运行：

```bash
sh tests/native/run.sh
```

JVM 单元测试使用标准 Gradle 任务：

```bash
./gradlew testDebugUnitTest
```

执行 `python tests/check.py --full` 时，这两组测试都会由统一入口调用。

## CEF 检查

`tests/cef/` 包含 Protocol known-answer tests、逻辑检查，以及针对 `omp-cef` 浏览器集成的回归测试。主要入口是：

```bash
tests/cef/verify_all.sh
```

部分 CEF 检查需要对应的 Native Build 或已连接的测试设备。请留意输出中被 Skip 的项目；跳过不等于测试通过。

## 修改代码时怎么跑

开始修改前可以先运行 Quick Check，留下一份当前状态。完成修改后再运行一次。如果改动涉及 Native Logic、网络、游戏接入或 Java 行为，建议运行 `--full`。准备发布版本前运行 `--release`。

自动化检查通过，只代表当前机器上测试集覆盖的项目通过了检查；实际进游戏验证仍然有必要。

## 源码致谢

本测试套件属于基于 [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) 继续开发的 SA-MP Mobile 工作版本。修改或重新发布时，请保留源码来源和第三方代码的权利声明。详见仓库根目录的 [NOTICE](../NOTICE.zh-CN.md)。
