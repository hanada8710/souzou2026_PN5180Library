#include "PN5180.h"
#include "PN5180NTAG213.h"

#define PN5180_NSS D1
#define PN5180_BUSY D2
#define PN5180_RST D3
PN5180NTAG213 pn5180_nfc(PN5180_NSS, PN5180_BUSY, PN5180_RST);
void setup() {
  delay(10000);  //シリアルモニタ用の待機時間
  //ここでマイコンのLEDをオフにする
  Serial.begin(115200);
  pn5180_nfc.begin();
  Serial.println("ハードウェアリセット...");
  pn5180_nfc.reset();
  Serial.println("------------------------------");

  Serial.println("製品バージョン読み取り中..."); //product version(当初のfirmware_ver)
  uint8_t product_ver[2];
  pn5180_nfc.readEEPROM(PRODUCT_VERSION, product_ver, sizeof(product_ver));
  Serial.print("Product version = ");
  Serial.print(product_ver[1]);
  Serial.print(".");
  Serial.println(product_ver[0]);
  Serial.println("------------------------------");

  Serial.println("ファームウェアバージョン読み取り中...");  //firmware version
  uint8_t firmware_ver[2];
  pn5180_nfc.readEEPROM(FIRMWARE_VERSION, firmware_ver, sizeof(firmware_ver));
  Serial.print("Firmware version = ");
  Serial.print(firmware_ver[1]);
  Serial.print(".");
  Serial.println(firmware_ver[0]);
  Serial.println("------------------------------");
  
  Serial.println("EEPROMバージョン読み取り中...");  //EEPROM version
  uint8_t eeprom_ver[2];
  pn5180_nfc.readEEPROM(EEPROM_VERSION, eeprom_ver, sizeof(eeprom_ver));
  Serial.print("EEPROM version = ");
  Serial.print(eeprom_ver[1]);
  Serial.print(".");
  Serial.println(eeprom_ver[0]);
  Serial.println("------------------------------");

  pn5180_nfc.setupRF();
  //ここでマイコンのLEDをオフにする
}

uint32_t loopCnt = 0;
void loop() {
  Serial.println("------------------------------");
  Serial.print("Loop #");
  Serial.println(loopCnt++);
  uint8_t uid[10];  //NTAG213は7バイト
  pn5180_nfc.reset(); //ハードウェアリセットによってRFもオフになる
  pn5180_nfc.loadRFconfig(0x00/*tx*/, 0x80/*rx*/);
  pn5180_nfc.setRF_on();
  bool is_tag = pn5180_nfc.readCardSerial(uid);
  if(is_tag == true) {
    Serial.print("タグが認識されました。UID = ");
    for(int i = 0; i < 7; i++) {
      Serial.print(uid[i] < 0x10 ? "0" : " ");
      Serial.print(uid[i], HEX/*16進数*/);
    }
    Serial.println();
    Serial.println("------------------------------");
    delay(1000);
    return;
  }

  //タグが認識されなかった場合
  Serial.println("タグが認識されませんでした。");
  delay(100);
}