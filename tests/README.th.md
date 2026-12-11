# การตรวจสอบและทดสอบโปรเจกต์

**[English](README.md) | ไทย | [简体中文](README.zh-CN.md)**

ไฟล์ในโฟลเดอร์นี้ใช้ตรวจสิ่งที่ยืนยันได้จากโปรเจกต์จริง เช่น ค่าตั้งต้นสำหรับ Build ข้อกำหนดของ Android รายละเอียดไฟล์ Native และการทดสอบที่เรียกใช้โค้ดของโปรเจกต์โดยตรง เราไม่ตั้งกฎจากการคาดเดาว่าฟีเจอร์หนึ่งควรเขียนอย่างไร เพราะกฎแบบนั้นมักล้าสมัยเมื่อโค้ดเปลี่ยนไป

## ใช้คำสั่งเดียวเรียกชุดทดสอบ

รันคำสั่งจากโฟลเดอร์หลักของ Repository:

```powershell
# ตรวจเร็วสำหรับงานประจำวัน
python tests/check.py

# ทดสอบชุดเต็ม
python tests/check.py --full

# ตรวจเข้มก่อนเตรียม Release
python tests/check.py --release
```

หากต้องการตรวจเฉพาะขั้น สามารถเลือกได้:

```powershell
python tests/check.py --stage compliance
python tests/check.py --stage platform
python tests/check.py --stage abi
python tests/check.py --stage apk
python tests/check.py --stage native
python tests/check.py --stage jvm
python tests/check.py --stage lint
```

คำสั่งแรกเหมาะกับการใช้ระหว่างพัฒนา ส่วน Full และ Release จะใช้เวลามากกว่า เพราะมีการ Compile และรันทดสอบเพิ่มเติม

## แต่ละขั้นตรวจอะไร

| ขั้น | ไฟล์ | สิ่งที่ตรวจ |
|---|---|---|
| 1 — Compliance | `checks/compliance.py` | ไฟล์ License และ Notice ที่ต้องมี, ไฟล์เกมและฟอนต์เชิงพาณิชย์ที่ห้ามใส่ใน Repository, ไฟล์ที่ต้อง Ignore, Secret หรือ Path เฉพาะเครื่องที่เผลอ Commit และ Line Ending ของ `gradlew` |
| 2 — Android platform | `checks/platform.py` | การรองรับ ABI ทั้งสองแบบ, NDK ที่กำหนดไว้, ค่าการ Package Native, ข้อกำหนดใน Manifest, ดัชนี Game Data และแพ็กเกจ MonetLoader |
| 3 — Native ABI | `checks/binary_abi.py` | สถาปัตยกรรม ELF ของทั้งสอง ABI, รายการ 537 Symbols ใน `Symbols.def`, JNI ที่ Export, การไม่มี `TEXTREL`, Dependencies ใน `DT_NEEDED` และข้อมูล Page Alignment 16 KB สำหรับ Android รุ่นใหม่ |
| 4 — APK | `checks/apk_verify.py` | เนื้อหาใน APK และ Native Libraries, Manifest หลัง Compile ด้วย `aapt2`, การจัดแนว ZIP ด้วย `zipalign` และลายเซ็นด้วย `apksigner` |
| 5 — Tests และ Lint | `checks/runners.py` | Native C++ Tests, Gradle JVM Unit Tests และ Android Lint เมื่อเลือกตรวจแบบเต็มหรือ Release |

รายละเอียดคำสั่งและเครื่องมือที่ใช้จริงอยู่ในไฟล์ Python ของแต่ละขั้น สามารถเปิดอ่านไฟล์เหล่านั้นได้เมื่อต้องการตรวจว่า Gate กำลังดูอะไรอยู่

## Native Tests และ JVM Tests

ชุดทดสอบ Native อยู่ที่ `tests/native/` ใช้ CMake, Ninja และ CTest เพื่อ Compile และรันบนเครื่องพัฒนา ตัวทดสอบไม่ได้ถูกรวมเข้าไปใน APK ปัจจุบันครอบคลุม BitStream และ Protocol, การบันทึก/เล่น Packet, Logic ส่วนกลางของ Client และการเทียบพฤติกรรมบางส่วนกับ Source ของ open.mp

บน WSL หรือ Linux สั่งรันได้โดยตรง:

```bash
sh tests/native/run.sh
```

ส่วน JVM Unit Tests ใช้ Gradle ตามปกติ:

```bash
./gradlew testDebugUnitTest
```

เมื่อรัน `python tests/check.py --full` ระบบจะเรียกทั้งสองชุดให้อัตโนมัติ

## CEF Tests

ใน `tests/cef/` มี Known-answer tests สำหรับ Protocol, Logic checks และ Regression tests ที่เกี่ยวข้องกับ Browser ของ `omp-cef` คำสั่งหลักคือ:

```bash
tests/cef/verify_all.sh
```

บางรายการต้องใช้ Native Build หรืออุปกรณ์ทดสอบที่เชื่อมต่ออยู่ ดูผลลัพธ์ของสคริปต์ด้วยว่า Test ไหนถูก Skip อย่านับรายการที่ Skip ว่าผ่านแล้ว

## ก่อนและหลังแก้โค้ด

ก่อนเริ่มงานจะรัน Quick Check ไว้เป็นค่าตั้งต้นก็ได้ หลังแก้โค้ดให้รันอีกครั้ง ถ้าแก้ Native Logic, Networking, Game Integration หรือพฤติกรรมฝั่ง Java ควรใช้ `--full` และก่อนเตรียม Release ให้ใช้ `--release`

ผลทดสอบผ่านหมายความว่าเงื่อนไขอัตโนมัติที่ชุดทดสอบครอบคลุมผ่านบนเครื่องนี้แล้ว ไม่ได้แปลว่าไม่ต้องเข้าเกมทดสอบจริง

## เครดิตซอร์ส

ชุดทดสอบนี้เป็นส่วนหนึ่งของ SA-MP Mobile working tree ที่พัฒนาต่อจาก [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/) เมื่อแก้ไขหรือเผยแพร่ต่อ ให้คงเครดิตของซอร์สและประกาศสิทธิ์ของโค้ดบุคคลที่สามไว้ด้วย ดู [NOTICE](../NOTICE.th.md) ที่โฟลเดอร์หลัก
