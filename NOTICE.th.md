# เครดิตซอร์สและข้อกำหนดด้านลิขสิทธิ์

**[English](NOTICE) | ไทย | [简体中文](NOTICE.zh-CN.md)**

## เครดิตซอร์ส

Working tree นี้พัฒนาต่อจาก Source Code ของ SA-MP Mobile ที่เผยแพร่ไว้ใน:

https://github.com/siwode1/samp-mobile/

เมื่อนำโค้ดไปแก้ไขหรือเผยแพร่ต่อ กรุณาคงเครดิตต้นทางนี้ไว้ และแยกให้ชัดเจนว่าส่วนใดเป็นการเปลี่ยนแปลงที่เกิดขึ้นภายหลัง ไม่ควรระบุว่างานที่เราแก้ไขเองเป็นผลงานของผู้พัฒนาต้นทาง

ประวัติของโครงการก่อนหน้านี้ยังให้เครดิต Alyn SA-MP Mobile ด้วย:

https://github.com/Fiki-io/Alyn-Samp-Mobile

เราเก็บ Copyright Header และ Attribution ที่มีอยู่ในไฟล์ Source ไว้ตามเดิม เครดิตของ Alyn เป็นส่วนหนึ่งของประวัติโครงการ และไม่ได้ใช้แทนเครดิต siwode1/samp-mobile ข้างต้น

## License ของโปรเจกต์

Source Code หลักของโปรเจกต์ระบุ License เป็น **GNU General Public License version 3.0 (GPL-3.0)** อ่านข้อความ License ฉบับเต็มได้ที่ [LICENSE](LICENSE)

ไลบรารีจากบุคคลที่สามมี License และ Copyright Notice ของตัวเอง รายการและไฟล์ License ที่มีอยู่ดูได้ที่ [THIRD_PARTY_NOTICES.md](third_party/licenses/THIRD_PARTY_NOTICES.md)

อย่าลบ Copyright Header ของผู้พัฒนาเดิม หรือ Notice ของไลบรารีภายนอกเมื่อแก้ไข Source Code

## ไฟล์เกมไม่ได้รวมอยู่ใน Repository

Repository นี้ไม่มีไฟล์ Proprietary ของ Rockstar Games ผู้ใช้ต้องเตรียมไฟล์เหล่านี้ไว้ในเครื่องจากสำเนาเกมที่ตนมีสิทธิ์ใช้งาน:

- Native Libraries ของ GTA: San Andreas Android v2.10 เช่น libGTASA.so และ libImmEmulatorJ.so
- APK Assets และ Game Data ของ GTA:SA รวมถึงไฟล์ OBB ที่เกี่ยวข้อง
- ไฟล์เกมอื่น ๆ ที่จำเป็นต่อการ Build ในเครื่อง

ไฟล์เหล่านี้ไม่ใช่ Source Code ของโปรเจกต์ ห้าม Commit เข้า Repository หรือแจกจ่ายไปพร้อมกับ Source

ฟอนต์ UI เชิงพาณิชย์ถูกนำออกและแทนด้วยฟอนต์ Open Source โดย License ของฟอนต์ที่ใช้มีบันทึกไว้ใน [THIRD_PARTY_NOTICES.md](third_party/licenses/THIRD_PARTY_NOTICES.md)

## ไลบรารีและโค้ดจากบุคคลที่สาม

โปรเจกต์มีการใช้หรืออ้างอิง Component เช่น AndroidModLoader, MonetLoaderOSS, Dear ImGui, spdlog, RapidJSON, RakNet, Opus, OpenAL Soft, UnRAR, 7-Zip และไลบรารีอื่น ๆ แต่ละตัวมีข้อกำหนดด้าน License และเครดิตต่างกัน ต้องปฏิบัติตามเงื่อนไขของแต่ละโครงการแยกกัน รายการฉบับเต็มและไฟล์ License อยู่ในโฟลเดอร์ [third_party/licenses/](third_party/licenses/)

BASS / BASS_SSL ใช้ตามเงื่อนไขของ Un4seen Developments ซึ่งอนุญาตให้ใช้ฟรีในงานที่ไม่ใช่เชิงพาณิชย์ หากจะเผยแพร่เชิงพาณิชย์ต้องขอ License แยกต่างหากจาก [Un4seen Developments](https://www.un4seen.com/)

UnRAR มีเงื่อนไขเพิ่มเติม กรุณาอ่าน [UnRAR-License.txt](third_party/licenses/UnRAR-License.txt) ก่อนแก้ไขหรือเผยแพร่ Component นี้

## ข้อจำกัดความรับผิดและความเกี่ยวข้อง

โปรเจกต์นี้ไม่มีส่วนเกี่ยวข้อง ไม่ได้รับการสนับสนุน และไม่ได้รับการรับรองจาก Rockstar Games, Take-Two Interactive หรือทีม SA-MP อย่างเป็นทางการ

GTA: San Andreas, Game Data, เครื่องหมายการค้า และไฟล์ Proprietary เป็นทรัพย์สินของเจ้าของสิทธิ์ตามกฎหมาย ห้ามนำ Binary, Assets, OBB หรือ Package ที่มีไฟล์เหล่านี้ไปเผยแพร่
