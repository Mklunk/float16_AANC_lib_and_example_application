#include "volume.h"

// Declaring the 32 bit unsigned values for the audio taper volume control
const uint32_t audioTaperArray[11] = {
    0,        //mute 0.0 * 10^6
    0,        //0 0.0 * 10^6
    51152,    //1 0.0511525 * 10^6
    109144,   //2 0.109144 * 10^6
    176091,   //3 0.176091 * 10^6
    255273,   //4 0.255273 * 10^6
    352183,   //5 0.352183 * 10^6
    477121,   //6 0.477121 * 10^6
    653213,   //7 0.653213 * 10^6
    954243,   //8 0.954243 * 10^6
    1000000   //9 1.0 * 10^6
};

volatile VolumeState runtimeVolumeState = VOLUME9;

volatile VolumeState previousRuntimeVolumeState = VOLUME9;

void volumeUp()
{
    switch (runtimeVolumeState) {
        case (VOLUME_MUTE):
            runtimeVolumeState = VOLUME5;
            break;
        case (VOLUME0):
        case (VOLUME1):
        case (VOLUME2):
        case (VOLUME3):
        case (VOLUME4):
        case (VOLUME5):
        case (VOLUME6):
        case (VOLUME7):
        case (VOLUME8):
            runtimeVolumeState++;
            break;
        case (VOLUME9):
            LOG_PRINT("runtimeVolumeState: MAX VOLUME ALREADY REACHED\n");
            break;
    }
}

void volumeDown()
{
    switch (runtimeVolumeState) {
        case (VOLUME_MUTE):
        case (VOLUME0):
            LOG_PRINT("runtimeVolumeState: MINIMUM VOLUME ALREADY REACHED\n");
            break;
        case (VOLUME1):
        case (VOLUME2):
        case (VOLUME3):
        case (VOLUME4):
        case (VOLUME5):
        case (VOLUME6):
        case (VOLUME7):
        case (VOLUME8):
        case (VOLUME9):
            runtimeVolumeState--;
            break;
    }
}

int mute()
{
    switch (runtimeVolumeState)
    {
        case (VOLUME_MUTE):
            runtimeVolumeState = previousRuntimeVolumeState;
            return UNMUTED;
            break;
        case (VOLUME0):
        case (VOLUME1):
        case (VOLUME2):
        case (VOLUME3):
        case (VOLUME4):
        case (VOLUME5):
        case (VOLUME6):
        case (VOLUME7):
        case (VOLUME8):
        case (VOLUME9):
            previousRuntimeVolumeState = runtimeVolumeState;
            runtimeVolumeState = VOLUME_MUTE;
            return MUTED;
            break;
        default:
            LOG_PRINT("ERROR UNEXPECTED VALUE.\n");
            return MUTE_ERROR;

    };
}

int isMuted()
{
    return runtimeVolumeState == VOLUME_MUTE;
}

// Getter functions
VolumeState getCurrentVolume()
{
    return runtimeVolumeState;
}

VolumeState getPreviousVolume()
{
    return previousRuntimeVolumeState;
}

uint32_t getAudioTaperValue(int index)
{
    if (index >= 0 && index < 11) {
        return audioTaperArray[index];
    }
    return 0; // Return 0 for invalid index
}

const uint32_t* getAudioTaperArray()
{
    return audioTaperArray;
}

// Setter functions
void setCurrentVolume(VolumeState volume)
{
    if (volume >= VOLUME_MUTE && volume <= VOLUME9) {
        runtimeVolumeState = volume;
    }
}

void setPreviousVolume(VolumeState volume)
{
    if (volume >= VOLUME_MUTE && volume <= VOLUME9) {
        previousRuntimeVolumeState = volume;
    }
}