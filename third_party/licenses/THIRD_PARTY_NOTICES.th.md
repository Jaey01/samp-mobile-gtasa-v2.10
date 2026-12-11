# ไลบรารีภายนอกและเงื่อนไขการใช้งาน

**[English](THIRD_PARTY_NOTICES.md) | ไทย | [简体中文](THIRD_PARTY_NOTICES.zh-CN.md)**

SA-MP Mobile มีการนำโค้ดและไลบรารีจากหลายโครงการมาใช้ รวมถึงมีบางส่วนที่อ้างอิง Specification ของโครงการอื่น ตารางด้านล่างรวบรวม Component ที่พบใน Repository นี้ ตำแหน่งที่ใช้งาน และ License หรือเงื่อนไขที่ระบุไว้ หากนำโค้ดไปเผยแพร่ต่อ ให้เก็บไฟล์ License และ Copyright Notice ที่เกี่ยวข้องไว้ด้วย

## ไลบรารีและส่วนประกอบ Open Source

| Component | ตำแหน่งใน Repository | License / เงื่อนไข | ต้นทาง |
|---|---|---|---|
| AndroidModLoader (`libAML.so`) | `app/src/main/jniLibs/*/libAML.so` | MIT | [AndroidModLoader](https://github.com/AndroidModLoader/AndroidModLoader) |
| MonetLoaderOSS (`libmonetloader.so`, `monetloader_lib.zip`) | `app/src/main/jniLibs/`, `app/src/main/assets/` | GPL-3.0; LuaJIT ที่รวมมาด้วยเป็น MIT และ LibreSSL มี Notice ของตัวเอง | [MonetLoaderOSS](https://github.com/xefinity/MonetLoaderOSS) |
| LuaJIT (`libluajit-5.1.so`) | `app/src/main/jniLibs/*/libluajit-5.1.so` | MIT | [LuaJIT](https://luajit.org/) |
| Dear ImGui | `app/src/main/cpp/SAMPMOBILE/Deps/Imgui/` | MIT | [Dear ImGui](https://github.com/ocornut/imgui) |
| spdlog / fmt ที่รวมมาด้วย | `app/src/main/cpp/SAMPMOBILE/Deps/spdlog/` | MIT | [spdlog](https://github.com/gabime/spdlog) |
| RapidJSON | `app/src/main/cpp/SAMPMOBILE/Deps/Rapidjson/` | MIT | [RapidJSON](https://github.com/Tencent/rapidjson) |
| GlossHook | `app/src/main/cpp/SAMPMOBILE/Memory/` | MIT | [And64InlineHook](https://github.com/Rprop/And64InlineHook) |
| Opus Audio Codec | `app/src/main/cpp/SAMPMOBILE/Deps/Opus/` | BSD 3-Clause | [Opus](https://opus-codec.org/) |
| RakNet (SA-MP fork) | `app/src/main/cpp/SAMPMOBILE/Deps/RakNet/` | BSD-style | [RakNet archive](https://github.com/facebookarchive/RakNet) |
| CLEO Android reference | `app/src/main/cpp/SAMPMOBILE/Game/CleoEngine.*` | BSD 3-Clause; ใช้อ้างอิง Specification | [CLEO-ANDROID](https://github.com/cleolibrary/CLEO-ANDROID) |
| omp-cef | `app/src/main/cpp/SAMPMOBILE/Cef/`, `app/src/main/java/com/sampmobile/game/ui/cef/` | MIT; ใช้อ้างอิง Protocol และ Client | [omp-cef](https://github.com/aurora-mp/omp-cef) |
| KCP (`ikcp`) | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/ikcp.{c,h}` | MIT | [KCP](https://github.com/skywind3000/kcp) |
| PicoSHA2 | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/picosha2.h` | MIT | [PicoSHA2](https://github.com/okdshin/PicoSHA2) |
| BLAKE2 reference code | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/blake2*` | CC0-1.0 / Apache-2.0 แล้วแต่ไฟล์ | [BLAKE2](https://github.com/BLAKE2/BLAKE2) |
| tiny-AES-c | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/aes.{c,h}` | Unlicense (Public Domain dedication) | [tiny-AES-c](https://github.com/kokke/tiny-AES-c) |
| TweetNaCl | `app/src/main/cpp/SAMPMOBILE/Cef/thirdparty/tweetnacl.{c,h}` | Public Domain | [TweetNaCl](https://tweetnacl.cr.yp.to/) |
| 7-Zip C SDK (`dec7z`) | `app/src/main/cpp/SAMPMOBILE/Deps/7zip/` | Public Domain | [7-Zip SDK](https://www.7-zip.org/sdk.html) |
| UnRAR (`decunrar`, `libSAMPArchive.so`) | `app/src/main/cpp/SAMPMOBILE/Deps/Unrar/` | UnRAR License ดู [UnRAR-License.txt](UnRAR-License.txt) | [RARLAB](https://www.rarlab.com/rar_add.htm) |
| OpenAL Soft (`libOpenAL*.so`) | `app/src/main/jniLibs/*/libOpenAL*.so` | LGPL-2.1 | [OpenAL Soft](https://github.com/kcat/openal-soft) |
| LLVM `libc++_shared.so` | `app/src/main/jniLibs/*/libc++_shared.so` | Apache-2.0 with LLVM exception | [LLVM](https://llvm.org/) |
| Roboto fonts | `app/src/main/res/font/roboto*.ttf` | Apache-2.0 | [Roboto](https://github.com/googlefonts/roboto-2) |
| Montserrat font resources | `app/src/main/res/font/montserrat*.xml` | SIL Open Font License 1.1 | [Google Fonts](https://fonts.google.com/specimen/Montserrat) |
| IP-to-country data | `app/src/main/res/raw/ipv4_country.bin` | CC0-1.0 | [ip-location-db](https://github.com/sapics/ip-location-db) |
| AndroidX, Material, OkHttp, Glide และ JUnit | ดาวน์โหลดผ่าน `gradle/libs.versions.toml` | Apache-2.0, BSD หรือ EPL-1.0 แล้วแต่แพ็กเกจ | Google Maven / Maven Central |

## Component ที่มีเงื่อนไขเฉพาะ

| Component | ใช้ที่ไหน | เงื่อนไขที่ควรรู้ |
|---|---|---|
| BASS / BASS_SSL (`libBASS*.so`) | ไลบรารีเสียงแบบ Prebuilt | ใช้งานได้ฟรีในกรณีที่ไม่ใช่เชิงพาณิชย์ หากจะเผยแพร่เชิงพาณิชย์ต้องขอ License เพิ่มจาก [Un4seen Developments](https://www.un4seen.com/) |
| GTA:SA Android v2.10 Runtime และ Game Data | ผู้ใช้เตรียมและ Extract ในเครื่องเอง ไม่ได้รวมอยู่ใน Source Repository | เป็นทรัพย์สินของ Rockstar Games / Take-Two Interactive ต้องมาจากสำเนาเกมที่ผู้ใช้มีสิทธิ์ใช้งาน และห้ามนำมาแจกจ่ายพร้อม Source นี้ |

License ของ UnRAR มีข้อกำหนดเพิ่มเติมเกี่ยวกับการสร้างโปรแกรมบีบอัด RAR ที่เข้ากันได้ และการแจกจ่าย Source ของ UnRAR ที่แก้ไขแล้ว กรุณาอ่าน [UnRAR-License.txt](UnRAR-License.txt) ฉบับเต็มก่อนแก้ไขหรือเผยแพร่ Component นี้

## เครดิตซอร์สของโปรเจกต์

Working tree นี้พัฒนาต่อจาก Source SA-MP Mobile ที่เผยแพร่ไว้ใน [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) ส่วนประวัติโครงการก่อนหน้านี้ยังให้เครดิต [Alyn SA-MP Mobile](https://github.com/Fiki-io/Alyn-Samp-Mobile) เครดิตของโปรเจกต์เป็นคนละส่วนกับ License ของไลบรารีภายนอกในตารางด้านบน

โค้ดหลักของโปรเจกต์ระบุ License เป็น **GNU GPL v3.0** ซึ่งไม่ได้ใช้แทนเงื่อนไข License เฉพาะของ Component แต่ละตัว
