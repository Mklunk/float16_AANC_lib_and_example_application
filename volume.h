#ifndef __VOLUME_H__
#define __VOLUME_H__

#include "fal_logging.h"
#include <stdint.h>

#define MUTED       (0)
#define UNMUTED     (1)
#define MUTE_ERROR  (5)

typedef enum {
    VOLUME_MUTE,
    VOLUME0,
    VOLUME1,
    VOLUME2,
    VOLUME3,
    VOLUME4,
    VOLUME5,
    VOLUME6,
    VOLUME7,
    VOLUME8,
    VOLUME9
} VolumeState;

// Function declarations
void volumeUp(void);
void volumeDown(void);
int mute(void);
int isMuted(void);

// Getter functions
VolumeState getCurrentVolume(void);
VolumeState getPreviousVolume(void);
uint32_t getAudioTaperValue(int index);
const uint32_t* getAudioTaperArray(void);

// Setter functions
void setCurrentVolume(VolumeState volume);
void setPreviousVolume(VolumeState volume);

#endif // __VOLUME_H__