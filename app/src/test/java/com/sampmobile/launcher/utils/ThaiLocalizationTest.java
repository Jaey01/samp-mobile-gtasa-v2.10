package com.sampmobile.launcher.utils;

import org.junit.Test;
import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;
import static org.junit.Assert.*;

public class ThaiLocalizationTest {
    @Test public void thaiLocaleAndUpdateMessages() {
        assertEquals("th", LocaleManager.normalize("TH"));
        assertEquals("th", LocaleManager.localeFor("th").getLanguage());
        try {
            I18n.setLanguage("th");
            assertEquals("ยกเลิก", I18n.tr("取消"));
            assertEquals("พบเวอร์ชันใหม่", I18n.tr("发现新版本"));
            assertEquals("กำลังดาวน์โหลด v1.2", I18n.trf("正在下载 v%s", "1.2"));
        } finally {
            I18n.setLanguage("zh");
        }
    }

    @Test public void thaiQueryLegacyAndUtf8() {
        String thai = "สวัสดี เซิร์ฟเวอร์ไทย";
        assertEquals(thai, SampQuery.decodeSmart(thai.getBytes(Charset.forName("windows-874")), "CP874", "Thai"));
        assertEquals(thai, SampQuery.decodeSmart(thai.getBytes(Charset.forName("TIS-620")), "TIS-620", ""));
        assertEquals(thai, SampQuery.decodeSmart(thai.getBytes(StandardCharsets.UTF_8), "CP874", "Thai"));
    }
}
