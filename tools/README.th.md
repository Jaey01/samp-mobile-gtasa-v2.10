# สคริปต์ Build และเครื่องมือสำหรับนักพัฒนา

**[English](README.md) | ไทย | [简体中文](README.zh-CN.md)**

ปกติไม่จำเป็นต้องเรียกสคริปต์ในโฟลเดอร์นี้เอง หากต้องการ Build ทั่วไปให้ใช้ `build_tool.bat` ที่โฟลเดอร์หลัก เมนูจะจัดการขั้นตอนเตรียมไฟล์และ Packaging ที่ใช้บ่อยให้

หน้านี้เขียนไว้สำหรับคนที่ต้องการรู้ว่าเมนูเรียกสคริปต์ตัวไหน ต้องการรันเครื่องมือแยกเอง หรือกำลังไล่หาสาเหตุของปัญหา Build

## โครงสร้างโฟลเดอร์

| โฟลเดอร์ | ใช้ทำอะไร |
|---|---|
| `tools/packaging/` | เมนู Build และสคริปต์สร้าง APK / Game Data ZIP |
| `tools/engine/` | เครื่องมือ Extract และตรวจสอบ GTA:SA v2.10 Runtime |
| `tools/gamedata/` | แปลงไฟล์เกมและ SA-MP ที่จำเป็นให้เป็น Game Data Package |
| `tools/netcap/` | เครื่องมืออ่านและเล่นซ้ำ Network Capture |

ระบบตรวจสอบและชุดทดสอบอยู่ใน `tests/` ไม่ได้อยู่ในโฟลเดอร์นี้

## สคริปต์ Packaging

| ไฟล์ | หน้าที่ |
|---|---|
| `menu.py` | เมนูสองภาษาที่เรียกผ่าน `build_tool.bat` ตรวจสภาพแวดล้อม ช่วยตั้งค่า `local.properties` จำตำแหน่ง PC GTA:SA และเรียกงานที่เลือก |
| `build_bundled_apk.py` | สร้าง APK ที่ฝัง Game Data ที่เลือกไว้ใน Assets ตัว Launcher จะแตกไฟล์ตอนเปิดครั้งแรก |
| `build_split.py` | สร้าง Plain APK และ Game Data ZIP แยกกัน เหมาะกับกรณีที่ต้องการแจกจ่ายหรืออัปเดตแอปกับข้อมูลเกมคนละชุด |
| `pkgutil.py` | ฟังก์ชันกลางสำหรับจัดการ Path, ตรวจ JDK, อ่านค่าตั้งค่าในเครื่อง, Test Signing และเรียก Gradle เป็นโมดูลภายใน ไม่ใช่สคริปต์สำหรับรันตรง ๆ |

สคริปต์ Build ทั้งสองตัวรับพารามิเตอร์หลักเหมือนกัน:

- `--edition lite|full|both` เลือกชุด Game Data ที่จะสร้าง
- `--rebuild` บังคับสร้าง Game Data ZIP ใหม่
- `--pc-samp <path>` ระบุโฟลเดอร์ PC GTA:SA ที่มีไฟล์ SA-MP 0.3.7 หากไม่ระบุ ระบบจะลองค้นหาจากตำแหน่งที่พบบ่อย

ตำแหน่งไฟล์ผลลัพธ์ตามปกติ:

```text
build/apk/          ไฟล์ APK ที่ Build เสร็จแล้ว
build/app/          ไฟล์ Output ของ Gradle
build/gamedata/     Game Data ZIP และ Cache
build/bundled-apk/  Assets ชั่วคราวสำหรับ Bundled APK
dist/               ไฟล์นำเข้าจากเครื่องและค่าตั้งค่า Build
```

โฟลเดอร์ `dist/` ใช้เก็บไฟล์ที่เตรียมไว้ในเครื่อง เช่น `gtasa*.apk`, OBB, ฟอนต์ (ถ้ามี), Keystore สำหรับทดสอบ และค่าตั้งค่า Packaging ที่เมนูจำไว้ อย่า Commit ไฟล์เกมที่มีลิขสิทธิ์หรือข้อมูล Signing

## เครื่องมือ GTA:SA Runtime

### `prepare_gtasa.py`

ใช้ Extract ไลบรารีและ Assets ขนาดเล็กที่จำเป็นต่อการ Build Android รับไฟล์ GTA:SA Android v2.10 จาก `dist/` หรือดึงจากอุปกรณ์ที่เชื่อมต่อผ่าน `--from-adb` ก็ได้

ตัวเลือกที่ใช้บ่อย:

- `--apk` ระบุไฟล์ APK หนึ่งไฟล์หรือหลายไฟล์
- `--from-adb` ดึงข้อมูลจากเกมที่ติดตั้งอยู่ในเครื่องผ่าน ADB
- `--libs-only` อัปเดตเฉพาะ Native Libraries โดยไม่ Extract Assets ส่วนอื่นใหม่
- `--clean` ลบไฟล์ Proprietary ที่ Extract ไว้ในเครื่อง

สคริปต์ยังจัดการ Fastman92 patch ที่พบใน v2.10 บางชุดด้วย หาก Runtime ที่มีอยู่เป็นไฟล์เก่า ให้ Extract ใหม่ก่อน Build รอบถัดไป

### `gtasa_inspect.py`

เครื่องมือวิเคราะห์ `libGTASA.so` แบบ Offline ใช้ค้นหา Symbol ตรวจ PLT/GOT และไล่ Cross-reference ของไลบรารีที่ Extract ไว้ เหมาะกับการวิเคราะห์ในเครื่อง ไม่ใช่เครื่องมือสำหรับเผยแพร่ Binary ของเกม

## ตัวสร้าง Game Data

`tools/gamedata/build_gamedata.py` ใช้สร้าง ZIP ที่ Launcher นำเข้าได้ โดยรวมข้อมูลที่จำเป็นจาก GTA:SA Android v2.10 กับไฟล์ PC GTA:SA / SA-MP 0.3.7 ที่โปรเจกต์ใช้

ตัวอย่าง:

```bash
python tools/gamedata/build_gamedata.py --pc-samp "/path/to/GTA San Andreas"
```

พารามิเตอร์ที่ใช้บ่อย:

- `--keep-audio` เก็บ Streamed Audio สำหรับรุ่น Full
- `--out` ระบุตำแหน่ง Output
- `--cjk-font` เลือกฟอนต์สำหรับข้อความภาษาจีน
- `--pc-samp` ระบุโฟลเดอร์เกม PC และ SA-MP

ตัวสร้าง Game Data ต้องใช้ Python 3.10 ขึ้นไป และติดตั้ง `numpy`

## เครื่องมือ Network Capture

ไฟล์ใน `tools/netcap/` ใช้ร่วมกับคำสั่งบันทึกข้อมูลในเกม `/netcap`:

- `ncapdump.cpp` อ่านไฟล์ Capture แล้วสรุป Packet ทีละรายการ
- `ncapreplay.cpp` เล่น Capture ซ้ำแบบ Offline เพื่อใช้ตรวจการ Parse Protocol

เครื่องมือทั้งสองถูก Build ร่วมกับ Native Test Project ใน `tests/native/` เพื่อให้ทำงานสอดคล้องกับโค้ดปัจจุบันใน `Net/Proto/`

## ไฟล์ที่เกิดขึ้นระหว่าง Build

ขั้นตอน Build อาจสร้างไฟล์เกมที่ Extract แล้ว, ZIP, APK, Signing Key และค่าตั้งค่าเฉพาะเครื่อง ไฟล์เหล่านี้เป็นไฟล์ทำงานในเครื่อง ไม่ใช่ Source Asset สำหรับ Commit ก่อนเพิ่มไฟล์จาก `dist/` หรือ `build/` ให้ตรวจ `.gitignore` ก่อนทุกครั้ง

ถ้าต้องการขั้นตอน Build แบบตั้งแต่ต้น ให้เริ่มจาก [README หลัก](../README.th.md) ส่วนการตรวจหลังแก้โค้ดอยู่ใน [tests/README.md](../tests/README.th.md)

## เครดิตซอร์ส

Working tree นี้พัฒนาต่อจาก SA-MP Mobile ที่เผยแพร่ไว้ใน [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) ประวัติซอร์สและเครดิตไลบรารีอื่น ๆ อยู่ใน [NOTICE](../NOTICE.th.md) ที่โฟลเดอร์หลัก
