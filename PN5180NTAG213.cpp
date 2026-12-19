#include <Arduino.h>
#include "PN5180NTAG213.h"
#include "PN5180.h"

PN5180NTAG213::PN5180NTAG213(uint8_t SSpin, uint8_t BUSYpin, uint8_t RSTpin) : PN5180(SSpin, BUSYpin, RSTpin) {}

bool PN5180NTAG213::setupRF() {
    Serial.println("RF設定ローディング中...");
    loadRFconfig(0x00/*tx*/, 0x80/*rx*/);
    Serial.println("ローディング完了");
    Serial.println("RFフィールドをオンにしています...");
    setRF_on();
    Serial.println("完了");

    return true;
}

uint16_t PN5180NTAG213::rxBytesReceived() {
    uint32_t rxStatus = 0;
    uint16_t len = 0;
    readRegister(RX_STATUS, &rxStatus);
    //下位9bitを取る
    len = (uint16_t)(rxStatus & 0x000001ff);
    return len;
}
/*
* buffer : must be 10 byte array

* buffer[0-1] : ATQA (2 bytes)
* buffer[2]   : SAK (1 byte)
* buffer[3-9] : UID (7 bytes)
*
* kind : 0 = REQA, 1 = WUPA
* REQA:IDLE状態のタグに応答を要求する
* WUPA:HALT状態のタグも含めて応答を要求する 
*
* return value:
* - 0 : no tag recognized
* - 7 : 7-byte UID
*/

bool PN5180NTAG213::activateTypeA(uint8_t *buf, uint8_t kind /*0 or 1*/) {
    uint8_t cmd[7];
    //TypeA プロトコルの読み込み
    loadRFconfig(0x0, 0x80);
    //OFF Crypto(暗号認証)
    writeRegisterWithAndMask(SYSTEM_CONFIG, 0xFFFFFFBF);
    //Clear RX CRC
    writeRegisterWithAndMask(CRC_RX_CONFIG, 0xFFFFFFFE);
    //Clear TX CRC
    writeRegisterWithAndMask(CRC_TX_CONFIG, 0xFFFFFFFE);
    //cmdの最後のbyteにREQA/WUPAをのせる
    cmd[0] = (kind == 0) ? 0x26 : 0x52;
    //cmd[0]を送信
    sendData(cmd, 1, 0x07);
    //ATQA(Answer To Request, Type A)の読み取り
    readData(2, buf);
    if(buf[0] != 0x44 || buf[1] != 0x00) return false; //タグ無しならば終了
    //アンチコリジョン1(UID情報取得)コマンドを送信,
    cmd[0] = 0x93;
    cmd[1] = 0x20;
    sendData(cmd, 2, 0x00);
    //5byte読み取り，cmd[3~]に格納する  (0x88, uid0, uid1, uid2, BCC0)
    readData(5, cmd+2);
    //受信データのCRC計算を有効にする
    writeRegisterWithOrMask(CRC_RX_CONFIG, 0x01);
    //送信データのCRC計算を有効にする
    writeRegisterWithOrMask(CRC_TX_CONFIG, 0x01);
    //アンチコリジョン1(対象の選択)コマンドを送信
    cmd[0] = 0x93;
    cmd[1] = 0x70;
    sendData(cmd, 7, 0x00);
    //SAK(Select Acknowledge)の読み取り
    readData(1, buf+2);
    //UIDの最初の3byteを格納(最初の0x88は無視)
    for(int i = 0; i < 3; i++) buf[3+i] = cmd[3+i];
    //Clear RX CRC
    writeRegisterWithAndMask(CRC_RX_CONFIG, 0xFFFFFFFE);
    //Clear TX CRC
    writeRegisterWithAndMask(CRC_TX_CONFIG, 0xFFFFFFFE);

    //アンチコリジョン2
    cmd[0] = 0x95;
    cmd[1] = 0x20;
    sendData(cmd, 2, 0x00);
    //5byte読み取り，cmd[3~]に格納する  (uid3, uid4, uid5, uid6, BCC1)
    readData(5, cmd+2);
    for(int i = 0; i < 4;i++) buf[6+i] = cmd[2+i];
    //受信データのCRC計算を有効にする
    writeRegisterWithOrMask(CRC_RX_CONFIG, 0x01);
    //送信データのCRC計算を有効にする
    writeRegisterWithOrMask(CRC_TX_CONFIG, 0x01);
    //アンチコリジョン2(選択)
    cmd[0] = 0x95;
    cmd[1] = 0x70;
    sendData(cmd, 7, 0x00);
    //SAKの読み取り
    readData(1, buf+2);
    return true;
}

//4ページ分の読み取り
bool PN5180NTAG213::NtagPagesRead(uint8_t start_page, uint8_t *buf) {
    bool success = false;
    uint16_t len;
    uint8_t cmd[2];
    //READコマンドを送信
    cmd[0] = 0x30;
    cmd[1] = start_page;
    sendData(cmd, 2, 0x00);
    delay(5);
    len = rxBytesReceived();
    if(len == 16) {
        readData(16, buf);
        success = true;
    }
    return success;
}

//1ページ(4byte)
uint8_t PN5180NTAG213::NtagPageWrite(uint8_t page, uint8_t *buf) {
    uint8_t cmd[2];
    //Clear RX CRC
    writeRegisterWithAndMask(CRC_RX_CONFIG, 0xFFFFFFFE);

    //Ntag書き込み手順1
    cmd[0] = 0xA2;
    cmd[1] = page;
    sendData(cmd, 2, 0x00);
    readData(1, cmd);   //cmd[0] & 0x0FがACK/NAKの判定に使える

    //Ntag書き込み手順2
    sendData(buf, 4, 0x00);
    delay(5);

    //ACK/NAKの読み取り
    readData(1, cmd);   //&cmd[0]

    //受信データのCRC計算を有効にする
    writeRegisterWithOrMask(CRC_RX_CONFIG, 0x01);
    return cmd[0];
}

bool PN5180NTAG213::NtagHalt() {
    uint8_t cmd[2];
    //Ntag Halt
    cmd[0] = 0x50;
    cmd[1] = 0x00;
    sendData(cmd, 2, 0x00);
    return true;
}

bool PN5180NTAG213::readCardSerial(uint8_t *buf) {
    uint8_t responce[10];
    // uint8_t uidLength = 7;
	// Always return 10 bytes
    // Offset 0..1 is ATQA
    // Offset 2 is SAK.
    // UID 7 bytes : offset 3 to 9 is UID
    for(int i = 0; i < 10; i++) responce[i] = 0;
    bool success = activateTypeA(responce, 1); //WUPAモード
    if(success == false) return false;
    for(int i = 0; i < 7; i++) buf[i] = responce[3+i];
    NtagHalt();
    return true;
}