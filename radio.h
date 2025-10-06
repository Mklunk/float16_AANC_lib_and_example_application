#include "pmsis.h"
#include "configurations.h"

#define RADIO_CHANNELS_STRING_SIZE      (10)

void checkRadioSignalCallback();
void radioStatsCallback();
void initRadio();
uint8_t setRadioChannel(int channelNum);
void setRadioVolume(uint8_t radioVolume);
void setRadioLowPowerMode(uint8_t enable, uint16_t sleepTime);
void sleepRadio();
void wakeUpRadio();
void requestRSSI();
void radioPowerOff();
void setRadioChannelQueryStatus(int value);
int getRadioChannelQueryStatus();
uint16_t getCurRadioRssiValue();
uint16_t getCurRadioChannel();
uint16_t changeRadioChannel(int channelNum);
void setCurRadioChannel(uint16_t newVal);
void radioBootEvtHandler(FalEvtAction action);
void radioChannelSelectEvtHandler(FalEvtAction action);
