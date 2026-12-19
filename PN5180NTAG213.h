#pragma once
#include "PN5180.h"

/*クラスpublic継承*/
class PN5180NTAG213 : public PN5180 {
public:
    PN5180NTAG213(uint8_t SSpin, uint8_t BUSYpin, uint8_t RSTpin);
private:
    //受信データのバイト数を取得
    uint16_t rxBytesReceived();
public:
    //NTAG213 TypeA
    bool activateTypeA(uint8_t *buf, uint8_t kind);
    /*4ページ分の読み取り*/
    bool NtagPagesRead(uint8_t start_page, uint8_t *buf);
    /*1ページ分の書き込み*/
    uint8_t NtagPageWrite(uint8_t page, uint8_t *buf);
    /*タグをHaltモードにする*/
    bool NtagHalt();

    /*ユーティリティ*/
    bool setupRF();
    bool readCardSerial(uint8_t *buf);
};
