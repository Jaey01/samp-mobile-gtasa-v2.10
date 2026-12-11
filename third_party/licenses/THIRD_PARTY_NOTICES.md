# Third-party components and licenses

**English | [ไทย](THIRD_PARTY_NOTICES.th.md) | [简体中文](THIRD_PARTY_NOTICES.zh-CN.md)**

SA-MP Mobile includes and refers to work from a number of other projects. The list below records the components identified in this repository, where they are used and the license or terms noted for them. Keep the relevant license texts and copyright notices with the code when redistributing it.

## Open-source components

| Component | Location in this repository | License / terms | Upstream |
|---|---|---|---|
| AndroidModLoader (`libAML.so`) | `app/src/main/jniLibs/*/libAML.so` | MIT | [AndroidModLoader](https://github.com/AndroidModLoader/AndroidModLoader) |
| MonetLoaderOSS (`libmonetloader.so`, `monetloader_lib.zip`) | `app/src/main/jniLibs/`, `app/src/main/assets/` | GPL-3.0; bundled LuaJIT is MIT and LibreSSL components carry their own notices | [MonetLoaderOSS](https://github.com/xefinity/MonetLoaderOSS) |
| LuaJIT (`libluajit-5.1.so`) | `app/src/main/jniLibs/*/libluajit-5.1.so` | MIT | [LuaJIT](https://luajit.org/) |
| Dear ImGui | `app/src/main/cpp/SAMPMOBILE/Deps/Imgui/` | MIT | [Dear ImGui](https://github.com/ocornut/imgui) |
| spdlog / bundled fmt | `app/src/main/cpp/SAMPMOBILE/Deps/spdlog/` | MIT | [spdlog](https://github.com/gabime/spdlog) |
| RapidJSON | `app/src/main/cpp/SAMPMOBILE/Deps/Rapidjson/` | MIT | [RapidJSON](https://github.com/Tencent/rapidjson) |
| GlossHook | `app/src/main/cpp/SAMPMOBILE/Memory/` | MIT | [And64InlineHook](https://github.com/Rprop/And64InlineHook) |
| Opus Audio Codec | `app/src/main/cpp/SAMPMOBILE/Deps/Opus/` | BSD 3-Clause | [Opus](https://opus-codec.org/) |
| RakNet (SA-MP fork) | `app/src/main/cpp/SAMPMOBILE/Deps/RakNet/` | BSD-style license | [RakNet archive](https://github.com/facebookarchive/RakNet) |
| CLEO Android reference | `app/src/main/cpp/SAMPMOBILE/Game/CleoEngine.*` | BSD 3-Clause; used as a specification reference | [CLEO-ANDROID](https://github.com/cleolibrary/CLEO-ANDROID) |
| omp-cef | `app/src/main/cpp/SAMPMOBILE/Cef/`, `app/src/main/java/com/sampmobile/game/ui/cef/` | MIT; protocol and client reference | [omp-cef](https://github.com/aurora-mp/omp-cef) |
| KCP (`ikcp`) | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/ikcp.{c,h}` | MIT | [KCP](https://github.com/skywind3000/kcp) |
| PicoSHA2 | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/picosha2.h` | MIT | [PicoSHA2](https://github.com/okdshin/PicoSHA2) |
| BLAKE2 reference code | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/blake2*` | CC0-1.0 / Apache-2.0, depending on the file | [BLAKE2](https://github.com/BLAKE2/BLAKE2) |
| tiny-AES-c | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/aes.{c,h}` | Unlicense (public domain dedication) | [tiny-AES-c](https://github.com/kokke/tiny-AES-c) |
| TweetNaCl | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/tweetnacl.{c,h}` | Public domain | [TweetNaCl](https://tweetnacl.cr.yp.to/) |
| 7-Zip C SDK (`dec7z`) | `app/src/main/cpp/SAMPMOBILE/Deps/7zip/` | Public domain | [7-Zip SDK](https://www.7-zip.org/sdk.html) |
| UnRAR (`decunrar`, `libSAMPArchive.so`) | `app/src/main/cpp/SAMPMOBILE/Deps/Unrar/` | UnRAR license; see [UnRAR-License.txt](UnRAR-License.txt) | [RARLAB](https://www.rarlab.com/rar_add.htm) |
| OpenAL Soft (`libOpenAL*.so`) | `app/src/main/jniLibs/*/libOpenAL*.so` | LGPL-2.1 | [OpenAL Soft](https://github.com/kcat/openal-soft) |
| LLVM `libc++_shared.so` | `app/src/main/jniLibs/*/libc++_shared.so` | Apache-2.0 with LLVM exception | [LLVM](https://llvm.org/) |
| Roboto fonts | `app/src/main/res/font/roboto*.ttf` | Apache-2.0 | [Roboto](https://github.com/googlefonts/roboto-2) |
| Montserrat font resources | `app/src/main/res/font/montserrat*.xml` | SIL Open Font License 1.1 | [Google Fonts](https://fonts.google.com/specimen/Montserrat) |
| IP-to-country data | `app/src/main/res/raw/ipv4_country.bin` | CC0-1.0 | [ip-location-db](https://github.com/sapics/ip-location-db) |
| AndroidX, Material, OkHttp, Glide and JUnit | Resolved through `gradle/libs.versions.toml` | Apache-2.0, BSD or EPL-1.0, depending on the package | Google Maven / Maven Central |

## Components with separate or limited terms

| Component | Where it is used | Terms to keep in mind |
|---|---|---|
| BASS / BASS_SSL (`libBASS*.so`) | Prebuilt audio libraries | The upstream terms allow free use for non-commercial purposes. Commercial distribution requires a separate license from [Un4seen Developments](https://www.un4seen.com/). |
| GTA:SA Android v2.10 runtime and game data | Supplied locally by the user; not included in the source repository | Rockstar Games / Take-Two Interactive proprietary content. It must be obtained from the user's own game copy and must not be redistributed with this source. |

The UnRAR license has additional restrictions concerning the creation of RAR-compatible archivers and redistribution of modified UnRAR source. Read the complete text in [UnRAR-License.txt](UnRAR-License.txt) before changing or redistributing that component.

## Project source credit

This working tree continues from the SA-MP Mobile source published at [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/). Earlier project history also credits [Alyn SA-MP Mobile](https://github.com/Fiki-io/Alyn-Samp-Mobile). These project-level credits are separate from the third-party component licenses listed above.

The main project code is marked as **GNU GPL v3.0** in the repository. That does not replace the individual terms of the components listed here.
