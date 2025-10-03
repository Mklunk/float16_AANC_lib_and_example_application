#ifndef __FG_H__
#define __FG_H__

#include "pmsis.h"

typedef int PcTestCases;
enum {
    RegularOperation_noFGTest = 0,
    DriverFFF_FGTest,
    DriverBFF_FGTest,
    DriverFB_FGTest,
    DriverPinna_FGTest,
    ExternalSpeakerFFF_FGTest,
    ExternalSpeakerBFF_FGTest,
    Passive_FGTest,
    ANC_FGTest,
    Transparency_FGTest,
    BoomMic_FGTest,
    RightPassThruState,
    EndTest_FGTest,
    StartTest_FGTest,
    GetFW, // return both right and left fw?
    GetVoltage,
    GetBTAddress,
    PowerOffTest
};

void startFGTestCase(PcTestCases testCase);

void setPCTestCaseStatus(PcTestCases testCase);
PcTestCases getPCTestCaseStatus();
void FGTestStart();
void FGTestEnd();
uint8_t isFGTestActive();

#endif // __FG_H__