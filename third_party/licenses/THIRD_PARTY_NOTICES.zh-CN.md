# 第三方组件与许可证

**[English](THIRD_PARTY_NOTICES.md) | [ไทย](THIRD_PARTY_NOTICES.th.md) | 简体中文**

SA-MP Mobile 使用了其他项目提供的代码和库，也参考了部分项目的技术规范。下表整理了本仓库中记录的组件、对应路径及其许可证或使用条款。重新发布代码时，请保留相关许可证文本和版权声明。

## 开源组件

| 组件 | 在本仓库中的位置 | 许可证 / 条款 | 上游项目 |
|---|---|---|---|
| AndroidModLoader (`libAML.so`) | `app/src/main/jniLibs/*/libAML.so` | MIT | [AndroidModLoader](https://github.com/AndroidModLoader/AndroidModLoader) |
| MonetLoaderOSS (`libmonetloader.so`, `monetloader_lib.zip`) | `app/src/main/jniLibs/`, `app/src/main/assets/` | GPL-3.0；其中 LuaJIT 为 MIT，LibreSSL 组件另有自己的声明 | [MonetLoaderOSS](https://github.com/xefinity/MonetLoaderOSS) |
| LuaJIT (`libluajit-5.1.so`) | `app/src/main/jniLibs/*/libluajit-5.1.so` | MIT | [LuaJIT](https://luajit.org/) |
| Dear ImGui | `app/src/main/cpp/SAMPMOBILE/Deps/Imgui/` | MIT | [Dear ImGui](https://github.com/ocornut/imgui) |
| spdlog / bundled fmt | `app/src/main/cpp/SAMPMOBILE/Deps/spdlog/` | MIT | [spdlog](https://github.com/gabime/spdlog) |
| RapidJSON | `app/src/main/cpp/SAMPMOBILE/Deps/Rapidjson/` | MIT | [RapidJSON](https://github.com/Tencent/rapidjson) |
| GlossHook | `app/src/main/cpp/SAMPMOBILE/Memory/` | MIT | [And64InlineHook](https://github.com/Rprop/And64InlineHook) |
| Opus Audio Codec | `app/src/main/cpp/SAMPMOBILE/Deps/Opus/` | BSD 3-Clause | [Opus](https://opus-codec.org/) |
| RakNet (SA-MP fork) | `app/src/main/cpp/SAMPMOBILE/Deps/RakNet/` | BSD-style | [RakNet archive](https://github.com/facebookarchive/RakNet) |
| CLEO Android reference | `app/src/main/cpp/SAMPMOBILE/Game/CleoEngine.*` | BSD 3-Clause；作为规范参考 | [CLEO-ANDROID](https://github.com/cleolibrary/CLEO-ANDROID) |
| omp-cef | `app/src/main/cpp/SAMPMOBILE/Cef/`, `app/src/main/java/com/sampmobile/game/ui/cef/` | MIT；协议和客户端参考 | [omp-cef](https://github.com/aurora-mp/omp-cef) |
| KCP (`ikcp`) | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/ikcp.{c,h}` | MIT | [KCP](https://github.com/skywind3000/kcp) |
| PicoSHA2 | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/picosha2.h` | MIT | [PicoSHA2](https://github.com/okdshin/PicoSHA2) |
| BLAKE2 reference code | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/blake2*` | CC0-1.0 / Apache-2.0，视具体文件而定 | [BLAKE2](https://github.com/BLAKE2/BLAKE2) |
| tiny-AES-c | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/aes.{c,h}` | Unlicense（公共领域声明） | [tiny-AES-c](https://github.com/kokke/tiny-AES-c) |
| TweetNaCl | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/tweetnacl.{c,h}` | Public Domain | [TweetNaCl](https://tweetnacl.cr.yp.to/) |
| 7-Zip C SDK (`dec7z`) | `app/src/main/cpp/SAMPMOBILE/Deps/7zip/` | Public Domain | [7-Zip SDK](https://www.7-zip.org/sdk.html) |
| UnRAR (`decunrar`, `libSAMPArchive.so`) | `app/src/main/cpp/SAMPMOBILE/Deps/Unrar/` | UnRAR License，见 [UnRAR-License.txt](UnRAR-License.txt) | [RARLAB](https://www.rarlab.com/rar_add.htm) |
| OpenAL Soft (`libOpenAL*.so`) | `app/src/main/jniLibs/*/libOpenAL*.so` | LGPL-2.1 | [OpenAL Soft](https://github.com/kcat/openal-soft) |
| LLVM `libc++_shared.so` | `app/src/main/jniLibs/*/libc++_shared.so` | Apache-2.0 WITH LLVM exception | [LLVM](https://llvm.org/) |
| Roboto fonts | `app/src/main/res/font/roboto*.ttf` | Apache-2.0 | [Roboto](https://github.com/googlefonts/roboto-2) |
| Montserrat font resources | `app/src/main/res/font/montserrat*.xml` | SIL Open Font License 1.1 | [Google Fonts](https://fonts.google.com/specimen/Montserrat) |
| IP-to-country data | `app/src/main/res/raw/ipv4_country.bin` | CC0-1.0 | [ip-location-db](https://github.com/sapics/ip-location-db) |
| AndroidX、Material、OkHttp、Glide 和 JUnit | 通过 `gradle/libs.versions.toml` 下载 | 根据具体包使用 Apache-2.0、BSD 或 EPL-1.0 | Google Maven / Maven Central |

## 具有单独或有限使用条件的组件

| 组件 | 用途 | 需要注意的条款 |
|---|---|---|
| BASS / BASS_SSL (`libBASS*.so`) | 预编译音频库 | 上游允许非商业用途免费使用。商业分发需要向 [Un4seen Developments](https://www.un4seen.com/) 另行取得许可证。 |
| GTA:SA Android v2.10 运行库和游戏数据 | 由用户在本地自行准备，不包含在源码仓库中 | 属于 Rockstar Games / Take-Two Interactive 的专有内容。必须由用户从自己有权使用的游戏副本中取得，不得随本源码重新分发。 |

UnRAR 许可证对制作兼容 RAR 的归档工具，以及重新分发修改后的 UnRAR 源码有额外限制。修改或分发该组件前，请先阅读完整的 [UnRAR-License.txt](UnRAR-License.txt)。

## 项目源码致谢

本工作版本继续基于 [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) 发布的 SA-MP Mobile 源码开发。项目历史中也保留了对早期上游项目 [Alyn SA-MP Mobile](https://github.com/Fiki-io/Alyn-Samp-Mobile) 的致谢。项目来源声明与上表中各第三方组件的许可证是两回事，需要分别保留。

仓库将项目主体代码标记为 **GNU GPL v3.0**。该许可证不会取代表中各个组件自己的许可证和使用条款。
