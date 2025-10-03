#pragma once
#include "pmsis.h"
#include "bsp/bsp.h"

typedef enum {
    BT_POWER_OFF,
    BT_POWER_ON,
    BT_LOW_POWER_SLEEP
} BT_Power_State;

void rebootBt();
void startBt();
void renameBt();
void analogSettings();
BT_Power_State getBtPowerState();
void btPower(BT_Power_State state);
uint8_t playTone();
uint8_t playToneDown();
uint8_t playBtTone();
uint8_t playRadioTone();
uint8_t playSrcSwitchTone();
uint8_t playModeTone();
uint8_t playRadioChannelNumber(uint8_t channelNum);
void getBtConfig();
void getBtSettings();
void acceptCall();
void btButton();
void getBtStatus();
const char* getBtAddress(void);
uint8_t getVolume();
void changeVolume(int isVolUp);