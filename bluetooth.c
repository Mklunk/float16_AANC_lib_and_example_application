/*
 * Copyright (C) 2021 GreenWaves Technologies
 * All rights reserved.
 *
 * This software may be modified and distributed under the terms
 * of the BSD license.  See the LICENSE file for details.
 *
 */

#include "pmsis.h"
#include "bluetooth.h"
#include "configurations.h"
#include "fxl6408Config.h"

#ifdef IS_LEFT_CUP

#define MAX_LINE_LENGTH 256 // Possible max rx value is 65535 for an at command, but not handling those yet.
#define MAX_COMMAND_LEN 150 // According to audioAgentManual- The maximum length for a command is 150 characters.

static PI_L2 char btRxChar[1] = {0};
static PI_L2 char btRxLine[MAX_LINE_LENGTH];
static PI_L2 char btRxLineBuffer[5][MAX_LINE_LENGTH];

static uint16_t btLineIdx = 0; // with uint16 the max lineIdx value is 65535
static uint8_t btBufferIdx = 0; // with uint8 the max btBufferIdx value is 255

static uint8_t ack=0;

static struct pi_device btUart2;
BT_Power_State btPowerState;

static pi_evt_t btWaitRxEvt, btWaitTxEvt;

typedef enum {
    A2DP_Disconnected,
    A2DP_Streaming,
    A2DP_Suspended
} A2DP_State;

typedef enum {
    AVRCP_Disconnected,
    AVRCP_Stopped,
    AVRCP_Playing,
    AVRCP_Paused
} AVRCP_State;

typedef enum {
    HFP_Disconnected,
    HFP_Idle,
    HFP_Outgoing,
    HFP_Incoming,
    HFP_Active,
} HFP_State;

typedef struct {
    A2DP_State a2dpState[3]; // x0
    int a2dpVol[3];
    AVRCP_State avrcpState[3]; //x1
    int avrcpVol[3];
    HFP_State hfpState[3]; // x3
    int hfpVol[3];
    int curProfile;
} ProfileStates; // x3

typedef struct {
    char devAddress[3][13];
    int isConnected[3];
    int numConnectedDevices;
    int curDevice; // need to have this set to 0 when not valid, so that we are not trying to talk to non existant devices. or maybe want it to be set to 99 or something and make the device values start att 0 to better equate to the indexes of the arrays?
    int isCurDeviceActive;
} Devices;

typedef struct {
    int isConnectable;
    int isDiscoverable;
    int isAdvertizing;
    int isScanUni;
} State;

typedef struct {
    int inGain;
    int outGain;
    int micBias;
    int preAmpEnable;
    int volIn;
    int volOut;
} AudioAnalog;

typedef struct {
    int format;
    int sampleRate;
    int param1;
    int param2;
    int param3;
} AudioDigital;

typedef struct {
    int input;  // 0 = analog 1 = digital
    int output; // 0 = analog 1 = digital
    AudioAnalog audioAnalog;
    AudioDigital audioDigital;
} Audio;

typedef struct {
    int mtu;
    int notif;
    int private;
    int host;
    int controller;
    char advertFlag[3];
    int advertType;
    char devAddress[13];
} BLEConfig;

typedef struct {
    Devices devices;
    ProfileStates profileStates;
    Audio audio;
    BLEConfig bleConfig;
    State state;
} BluetoothConfig;

static BluetoothConfig btConfig;

static int str_to_int(const char* str) {
    int result = 0;
    int sign = 1;
    
    // Handle negative numbers
    if (*str == '-') {
        sign = -1;
        str++;
    }
    
    // Convert each digit
    while (*str >= '0' && *str <= '9' && *str != '\0') {
        result = result * 10 + (*str - '0');
        str++;
        
    }
    // LOG_PRINT("%d", result);
    
    return sign * result;
}

static int char_to_int(char letter) { // todo: need to make this convert a hex val to int instead so that it can handle a b c for the profile version
    int result = -1;    

    // Convert each digit
    if (letter >= '0' && letter <= '9') {
        result = (letter - '0');
    }
    
    return result;
}

int bin_to_dec(const char* binary_str) {
    int decimal = 0;
    
    // Loop through each character in the string
    while (*binary_str) {
        // Shift left by 1 (multiply by 2)
        decimal <<= 1;
        
        // Add current bit (0 or 1)
        if (*binary_str == '1') {
            decimal += 1;
        } 
        // Skip invalid characters
        else if (*binary_str != '0') {
            return -1;  // Return error for invalid characters
        }
        
        binary_str++;
    }
    
    return decimal;
}

// Returns pointer to next token and updates str_ptr to point to remainder of string
// Returns NULL if no more tokens
char* get_next_token(char** str_ptr, char* token_buffer, int buffer_size) {
    char* str = *str_ptr;
    
    // Check for NULL or empty string
    if (!str || !*str) {
        return NULL;
    }

    // Skip leading spaces
    while (*str == ' ') {
        str++;
    }

    // Check if we hit the end after skipping spaces
    if (!*str) {
        *str_ptr = str;
        return NULL;
    }

    // Find next space or end of string
    char* next_space = strchr(str, ' ');
    int len;

    if (next_space) {
        len = next_space - str;
        strncpy(token_buffer, str, len < buffer_size - 1 ? len : buffer_size - 1);
        token_buffer[len < buffer_size - 1 ? len : buffer_size - 1] = '\0';
        *str_ptr = next_space + 1;  // Move to character after space
    } else {
        // Last token
        len = strlen(str);
        strncpy(token_buffer, str, len < buffer_size - 1 ? len : buffer_size - 1);
        token_buffer[len < buffer_size - 1 ? len : buffer_size - 1] = '\0';
        *str_ptr = str + len;  // Move to end of string
    }

    return token_buffer;
}

uint8_t isValidDeviceId(int device)
{
    if (device < 0 || device >= 3)
    {
        LOG_PRINT("Error: Invalid device -> %d\n", device); 
        return 0;
    }
    else
    {
        return 1;
    }
}

uint8_t isValidProfileId(int profile)
{
    if (profile < 0 || profile > 9) // currently do not handle profile values above 9 (no abc hex vals)
    {  
        LOG_PRINT("Error: Invalid profile -> %d\n", profile);  
        return 0; 
    }
    else
    {
        return 1;
    }
}

uint8_t isValidLinkId(int device, int profile)
{
    if (!isValidDeviceId(device))
    {
        return 0;
    }
    else if (!isValidProfileId(profile)) // currently do not handle profile values above 9 (no abc hex vals)
    {
        return 0; 
    }
    else
    {
        return 1;
    }
}

uint8_t isCurDevice(int deviceNum)
{
    return deviceNum == btConfig.devices.curDevice;
}

uint8_t isCurDeviceActive()
{
    return btConfig.devices.isCurDeviceActive;
}

void saveConnectedDevice(int deviceNum)
{
    if  (btConfig.devices.isConnected[deviceNum] != 1)
    {
        btConfig.devices.isConnected[deviceNum] = 1;
        btConfig.devices.numConnectedDevices++; // dont know if we need this if we use isActive instead
    }
    // todo add a check for if there is a name on the device and if not send a request for one.
}

void removeConnectedDevice(int deviceNum)
{
    if (isCurDevice(deviceNum))
    {
        btConfig.devices.curDevice = 99;
        btConfig.devices.isCurDeviceActive = 0;
    }

    if  (btConfig.devices.isConnected[deviceNum] != 0)
    {
        btConfig.devices.isConnected[deviceNum] = 0;
        btConfig.devices.devAddress[deviceNum][0] = '\0';
        btConfig.devices.numConnectedDevices--;
        // todo maybe also set all the profiles back to idle here too
    }
}

void parse_line(char *line) 
{
    // either need to be clearing throughout or after, cant just make a new var for each of these lines...
    char *key = NULL; // todo: make key an enum so that I can do a switch statment instead of string compares. (hopefully reduce processing time a bit)
    char *value = NULL;
    char *equal_sign = NULL;
    int cmdDeviceNum = 99;
    int cmdProfileNum = 99;

    // LOG_PRINT("%s\n", line); 

    if(strncmp(line, "OK", 2) == 0){   ack = 1;  return;}
    else if(strncmp(line, "PAIR_OK", 7) == 0) { ack = 1;    return;}
    else if(strncmp(line, "LOCAL_ADDR=", 11) == 0){   
        ack = 1;
        strncpy(btConfig.bleConfig.devAddress, line+11, 12);
        btConfig.bleConfig.devAddress[12] = '\0';
        return;
    }
    else if(strncmp(line, "CALL", 4) == 0) 
    {
        HFP_State state;
        if(strncmp(line+5, "INCOMING_END", 12) == 0) // I assume there is also an outgoing end
        {
            cmdDeviceNum = char_to_int(line[24])-1;
            state = HFP_Disconnected; // use this to signal it is no longer active but was previously

        }
        else if(strncmp(line+5, "INCOMING", 8) == 0) 
        {
            cmdDeviceNum = char_to_int(line[18])-1;
            state = HFP_Incoming;

        }
        else if(strncmp(line+5, "TRANSFERED", 10) == 0) 
        {
            cmdDeviceNum = char_to_int(line[20])-1;
            state = HFP_Disconnected;

        }
        else if(strncmp(line+5, "ACTIVE", 6) == 0) 
        {
            cmdDeviceNum = char_to_int(line[16])-1;
            state = HFP_Active;
        }
        else if(strncmp(line+5, "OUTGOING", 8) == 0) 
        {
            cmdDeviceNum = char_to_int(line[18])-1;
            state = HFP_Outgoing;
        }
        else if(strncmp(line+5, "IDLE", 4) == 0) 
        {
            cmdDeviceNum = char_to_int(line[14])-1;
            state = HFP_Idle;
        }
        else {  return; }      // todo: handle these cases outgoing end, and phone call end in general if that is not covered with incoming/outgoing end
        
        if (isValidDeviceId(cmdDeviceNum)) // valid device numbers
        {
            if (state == HFP_Disconnected)
            {
                btConfig.devices.isCurDeviceActive = 0; // another device could take over on next music stream notif
                state =  HFP_Idle;
            }
            else if (state != HFP_Idle)
            {
                btConfig.devices.curDevice = cmdDeviceNum;
                btConfig.profileStates.curProfile = 3; // no need to collect the profile number from the cmd bc we know it will be 3 if it is this message type
                btConfig.devices.isCurDeviceActive = 1;
                // LOG_PRINT("curDevice: %d (call %d)\n", cmdDeviceNum, state);
            }

            saveConnectedDevice(cmdDeviceNum);
            btConfig.profileStates.hfpState[cmdDeviceNum] = state;
        }
        
        return;
    }
    else if(strncmp(line, "STATE", 5) == 0) 
    {
        key = line;
        line[5] = '\0'; // Replace ' ' with null terminator
        value = line + 6;
    }
    else if(strncmp(line, "AVRCP", 5) == 0) 
    {
        if(strncmp(line+6, "PAUSE", 5) == 0) 
        {
            cmdDeviceNum = char_to_int(line[12])-1; // todo add error checking to all of these and also error check the second number (making sure it is 1 when i am looking at a avrcp specific setting etc)
            if (isValidDeviceId(cmdDeviceNum))
            {
                saveConnectedDevice(cmdDeviceNum);
                btConfig.profileStates.avrcpState[cmdDeviceNum] = AVRCP_Paused;

                if (isCurDevice(cmdDeviceNum) && isCurDeviceActive())
                {
                    // LOG_PRINT("deactive suspend\n");
                    btConfig.devices.isCurDeviceActive = 0;
                }
            }
        }
        else if(strncmp(line+6, "PLAY", 4) == 0) 
        {
            cmdDeviceNum = char_to_int(line[11])-1;
            if (isValidDeviceId(cmdDeviceNum))
            {
                // LOG_PRINT("play %d\n", cmdDeviceNum);
                saveConnectedDevice(cmdDeviceNum);
                btConfig.profileStates.avrcpState[cmdDeviceNum] = AVRCP_Playing;                
            }

        }
        return;
    }
    else if(strncmp(line, "A2DP_STREAM", 11) == 0) 
    { 
        // LOG_PRINT("a2dp\n");
        // LOG_PRINT("%s\n", line);
        if(strncmp(line, "A2DP_STREAM_SUSPEND", 19) == 0) 
        {
            cmdDeviceNum = char_to_int(line[20])-1;
            if (isValidDeviceId(cmdDeviceNum))
            {
                saveConnectedDevice(cmdDeviceNum);
                btConfig.profileStates.a2dpState[cmdDeviceNum] = A2DP_Suspended;
                
                if (isCurDevice(cmdDeviceNum) && isCurDeviceActive())
                {
                    // LOG_PRINT("deactive suspend\n");
                    btConfig.devices.isCurDeviceActive = 0;
                }
            }
            
        }
        else if(strncmp(line, "A2DP_STREAM_START", 17) == 0) 
        {
            cmdDeviceNum = char_to_int(line[18])-1;
            if (isValidDeviceId(cmdDeviceNum))
            {
                saveConnectedDevice(cmdDeviceNum);
                btConfig.profileStates.a2dpState[cmdDeviceNum] = A2DP_Streaming;

                if (!isCurDeviceActive())
                {
                    // LOG_PRINT("active stream\n");
                    btConfig.devices.curDevice = cmdDeviceNum;
                    btConfig.devices.isCurDeviceActive = 1;
                }
            }
            
        }
        return;
    }
    else if(strncmp(line, "ABS_VOL", 7) == 0) 
    {
    // LOG_PRINT("%s\n", line); 
        // LOG_PRINT("abs\n");
        key = line;
        line[7] = '\0'; // Replace ' ' with null terminator
        value = line + 8;
    }
    else if(strncmp(line, "LINK ", 5) == 0) // adding the space after this bc there is a different link word in the config settings, handle later
    {
        // LOG_PRINT("%s\n", line); 
        key = line;
        cmdDeviceNum = char_to_int(line[5])-1;
        cmdProfileNum = char_to_int(line[6]);

        if (!isValidLinkId(cmdDeviceNum, cmdProfileNum)) {  return; }        

        saveConnectedDevice(cmdDeviceNum);   

        line[4] = '\0'; // Replace ' ' with null terminator
        value = line + 8;  
    }
    else if(strncmp(line, "OPEN_OK", 7) == 0) 
    {
        key = line;
        cmdDeviceNum = char_to_int(line[8])-1;
        cmdProfileNum = char_to_int(line[9]);

        if (!isValidLinkId(cmdDeviceNum, cmdProfileNum)) {  return; }  

        saveConnectedDevice(cmdDeviceNum);
        if (!isCurDeviceActive() && !isCurDevice(cmdDeviceNum))
        {
            // LOG_PRINT("curDevice: %d (open ok)\n", cmdDeviceNum);
            btConfig.devices.curDevice = cmdDeviceNum; // if there is not an active device when you connect a new one, make that one the cur device, but do not set it to active, that way volume changes go on that device, but it does not override if there is another connected. 
        }
        

        // todo: send a getVolume request!!!!!!!!

        line[7] = '\0'; // Replace ' ' with null terminator
        value = line + 11;  
    }
    else if(strncmp(line, "CLOSE_OK", 8) == 0) 
    {
        key = line;
        cmdDeviceNum = char_to_int(line[9])-1;
        cmdProfileNum = char_to_int(line[10]);

        if (!isValidLinkId(cmdDeviceNum, cmdProfileNum)) {  return; } 

        removeConnectedDevice(cmdDeviceNum);

        switch (cmdProfileNum)
        {
        case 0:
            btConfig.profileStates.a2dpState[cmdDeviceNum] = A2DP_Disconnected;
            break;
        case 1:
            btConfig.profileStates.avrcpState[cmdDeviceNum] = AVRCP_Disconnected;
            break;;
        case 3:
            btConfig.profileStates.hfpState[cmdDeviceNum] = HFP_Disconnected;
            break;
        default:
            break;
        }
        line[8] = '\0'; // Replace ' ' with null terminator
        value = line + 12;  
    }
    else if ((equal_sign = strchr(line, '=')))
    {
        *equal_sign = '\0'; // Replace '=' with null terminator
        key = line;
        value = equal_sign + 1;
    }
    else if(strncmp(line+3, "ANLG-IN", 7) == 0)
    {
        btConfig.audio.audioAnalog.volIn = str_to_int(line+11);
        // LOG_PRINT("vol: %d\n", btConfig.audio.audioAnalog.volIn);
    }
    else if(strncmp(line+3, "ANLG-OUT", 8) == 0)
    {
        btConfig.audio.audioAnalog.volOut = str_to_int(line+12);
        // LOG_PRINT("vol: %d\n", btConfig.audio.audioAnalog.volOut);
    }
    else if(strncmp(line+3, "A2DP", 4) == 0)
    {
        cmdDeviceNum = char_to_int(line[0])-1;
        cmdProfileNum = char_to_int(line[1]);

        if (!isValidLinkId(cmdDeviceNum, cmdProfileNum)) {  return; } 

        btConfig.profileStates.a2dpVol[cmdDeviceNum] = str_to_int(line+8);
        saveConnectedDevice(cmdDeviceNum);
        // LOG_PRINT("a2dp vol: %d\n", btConfig.profileStates.a2dpVol[cmdDeviceNum]);
    }
    else if(strncmp(line+3, "HFP", 3) == 0)
    {
        cmdDeviceNum = char_to_int(line[0])-1;
        cmdProfileNum = char_to_int(line[1]);

        if (!isValidLinkId(cmdDeviceNum, cmdProfileNum)) {  return; } 

        btConfig.profileStates.hfpVol[cmdDeviceNum] = str_to_int(line+7);
        saveConnectedDevice(cmdDeviceNum);
        // LOG_PRINT("hfp vol: %d\n", btConfig.profileStates.hfpVol[cmdDeviceNum]);
    }
    else {   return;  }
        
    if (key && value) {
        
        const char* current = value; // Skip "BLE_CONFIG="
        char buffer[32];
        int field = 0; 
        
        while (get_next_token(&current, buffer, sizeof(buffer))) 
        {
            if (strncmp(key, "BLE_CONFIG", 10) == 0 && field < 8) // not sure if we need this 8 part
            {
                // Parse field based on position
                switch (field) {
                    case 0: // MTU
                        btConfig.bleConfig.mtu = str_to_int(buffer);
                        break;
                    case 1: // Notification
                        btConfig.bleConfig.notif = (strcmp(buffer, "ON") == 0) ? 1 : 0;
                        break;
                    case 2: // Private
                        btConfig.bleConfig.private = (strcmp(buffer, "ON") == 0) ? 1 : 0;
                        break;
                    case 3: // Host
                        btConfig.bleConfig.host = str_to_int(buffer);
                        break;
                    case 4: // Controller
                        btConfig.bleConfig.controller = str_to_int(buffer);
                        break;
                    case 5: // AdvertFlag
                        strncpy(btConfig.bleConfig.advertFlag, buffer, 2);
                        btConfig.bleConfig.advertFlag[2] = '\0';
                        break;
                    case 6: // AdvertType
                        btConfig.bleConfig.advertType = str_to_int(buffer);
                        break;
                    case 7: // DevAddress
                        // The address is sent somewhere else as well, and for some reason when it is sent here we only rx the first half correctly, so reading it elsewhere instead!
                        // strncpy(btConfig.bleConfig.devAddress, buffer, 12);
                        // btConfig.bleConfig.devAddress[12] = '\0';
                        break;
                }    
            }
            else if (strcmp(key, "LINK") == 0 && field < 4) 
            {
                // LOG_PRINT("%s\n", line); 
                // Parse field based on position
                switch (field) {
                    case 0: // input
                        // ignore "CONNECTED"
                        break;
                    case 1: // output
                        // ignore "profile name"
                        break;
                    case 2:
                        strncpy(btConfig.devices.devAddress[cmdDeviceNum], buffer, 12);
                        btConfig.devices.devAddress[cmdDeviceNum][12] = '\0';
                        break;
                    case 3:
                        switch (cmdProfileNum)
                        {
                        case 0:
                            if(strncmp(buffer, "STREAMING", 9) == 0) 
                            {
                                btConfig.profileStates.a2dpState[cmdDeviceNum] = A2DP_Streaming;
                                btConfig.devices.curDevice = cmdDeviceNum;
                                btConfig.devices.isCurDeviceActive = 1;
                                // LOG_PRINT("curDevice: %d (link stream)\n", cmdDeviceNum);
                            }
                            else if(strncmp(buffer, "SUSPENDED", 9) == 0) 
                            {
                                btConfig.profileStates.a2dpState[cmdDeviceNum] = A2DP_Suspended;
                                // LOG_PRINT("suspend\n");
                            }
                            else{
                                // LOG_PRINT("else stream\n");
                            }
                            break;
                        case 1:
                            if(strncmp(buffer, "STOPPED", 7) == 0) 
                            {
                                btConfig.profileStates.avrcpState[cmdDeviceNum] = AVRCP_Stopped;
                                // LOG_PRINT("stop\n");
                            }
                            else if(strncmp(buffer, "PLAYING", 7) == 0) 
                            {
                                btConfig.profileStates.avrcpState[cmdDeviceNum] = AVRCP_Playing;
                            }
                            else if(strncmp(buffer, "PAUSED", 6) == 0) 
                            {
                                btConfig.profileStates.avrcpState[cmdDeviceNum] = AVRCP_Paused;
                            }
                            else{
                                // LOG_PRINT("else play\n");
                            }
                            break;
                        case 3:
                            if(strncmp(buffer, "IDLE", 4) == 0) 
                            {
                                btConfig.profileStates.hfpState[cmdDeviceNum] = HFP_Idle;
                                // LOG_PRINT("idle\n");
                            }
                            else if(strncmp(buffer, "OUTGOING", 7) == 0) 
                            {
                                btConfig.profileStates.hfpState[cmdDeviceNum] = HFP_Outgoing;
                                // see the below comment for explanation of curDevice thoughts
                                btConfig.devices.curDevice = cmdDeviceNum;
                                btConfig.devices.isCurDeviceActive = 1;
                                // LOG_PRINT("curDevice: %d (link outgoing)\n", cmdDeviceNum);
                            }
                            else if(strncmp(buffer, "INCOMING", 8) == 0) 
                            {
                                btConfig.profileStates.hfpState[cmdDeviceNum] = HFP_Incoming;
                                // technically when you get a call it does flip to the device being called being the active device, but if you decline the call then it will go back to whatever it was before and you will see a play/stream message for  the other device, so it might not make sense to flip it here and instead wait till the call is active? but then you can't change the volume correctly while it is ringing so I think that is wrong. I will sent it to change for now.
                                btConfig.devices.curDevice = cmdDeviceNum;
                                btConfig.devices.isCurDeviceActive = 1;
                                // LOG_PRINT("curDevice: %d (link incoming)\n", cmdDeviceNum);
                            }
                            else if(strncmp(buffer, "ACTIVE", 6) == 0) 
                            {
                                btConfig.profileStates.hfpState[cmdDeviceNum] = HFP_Active;
                                btConfig.devices.curDevice = cmdDeviceNum;
                                btConfig.devices.isCurDeviceActive = 1;
                                // LOG_PRINT("curDevice: %d (link active)\n", cmdDeviceNum);
                            }
                            else
                            {
                                // LOG_PRINT("call\n");
                            }
                            break;
                        default:
                            break;
                        }
                        break;
                }    
            }
            else if (strcmp(key, "OPEN_OK") == 0 && field < 2) 
            {
                // Parse field based on position
                switch (field) {
                    case 0: // input
                        // ignore
                        break;
                    case 1: // output
                        strncpy(btConfig.devices.devAddress[cmdDeviceNum], buffer, 12);
                        btConfig.devices.devAddress[cmdDeviceNum][12] = '\0';
                        break;
                }    
            }
            else if (strcmp(key, "STATE") == 0 && field < 4) 
            {
                // Parse field based on position
                switch (field) {
                    case 0:
                        if(strncmp(buffer, "CONNECTABLE[ON]", 15) == 0) 
                        {
                            btConfig.state.isConnectable = 1;
                        }
                        else if(strncmp(buffer, "CONNECTABLE[OFF]", 16) == 0) 
                        {
                            btConfig.state.isConnectable = 0;
                        }
                        break;
                    case 1: 
                        if(strncmp(buffer, "DISCOVERABLE[ON]", 16) == 0) 
                        {
                            btConfig.state.isDiscoverable = 1;
                        }
                        else if(strncmp(buffer, "DISCOVERABLE[IDLE]", 18) == 0) 
                        {
                            btConfig.state.isDiscoverable = 0;
                        }
                        break;
                    case 2: 
                        if(strncmp(buffer, "ADVERTISING[ON]", 15) == 0) 
                        {
                            btConfig.state.isAdvertizing = 1;
                        }
                        else if(strncmp(buffer, "ADVERTISING[OFF]", 16) == 0) 
                        {
                            btConfig.state.isAdvertizing = 0;
                        }
                        break;
                    case 3:
                        if(strncmp(buffer, "SCAN_UNI[ON]", 12) == 0) 
                        {
                            btConfig.state.isScanUni = 1;
                        }
                        else if(strncmp(buffer, "SCAN_UNI[OFF]", 13) == 0) 
                        {
                            btConfig.state.isScanUni = 0;
                        }
                        break;
                }    
            }
            else if (strcmp(key, "ABS_VOL") == 0 && field < 2) 
            {
                // Parse field based on position
                switch (field) {
                    case 0: // input
                        cmdDeviceNum = char_to_int(buffer[0])-1;
                        cmdProfileNum = char_to_int(buffer[1]);
                        // todo error check the values
                        break;
                    case 1: // output
                        switch (cmdProfileNum)
                        {
                        case 0:
                            btConfig.profileStates.a2dpVol[cmdDeviceNum] = str_to_int(buffer);
                            break;
                        case 1:
                        // diverting the avrcp to also say a2dp because they are the same volume
                            btConfig.profileStates.a2dpVol[cmdDeviceNum] = str_to_int(buffer);
                            break;
                        case 3:
                            btConfig.profileStates.hfpVol[cmdDeviceNum] = str_to_int(buffer);
                            break;
                        default:
                            break;
                        }
                        break;
                }    
            }
            else if (strcmp(key, "AUDIO") == 0 && field < 2) 
            {
                // Parse field based on position
                switch (field) {
                    case 0: // input
                        btConfig.audio.input = str_to_int(buffer);
                        break;
                    case 1: // output
                        btConfig.audio.output = str_to_int(buffer);
                        break;
                }    
            }
            else if (strcmp(key, "AUDIO_ANALOG") == 0 && field < 4) 
            {
                // Parse field based on position
                switch (field) {
                    case 0: // inGain
                        btConfig.audio.audioAnalog.inGain = str_to_int(buffer);
                        break;
                    case 1: // outGain
                        btConfig.audio.audioAnalog.outGain = str_to_int(buffer);
                        break;
                    case 2: // micBias
                        btConfig.audio.audioAnalog.micBias = str_to_int(buffer);
                        break;
                    case 3: // preamp enable
                        btConfig.audio.audioAnalog.preAmpEnable = (strcmp(buffer, "ON") == 0) ? 1 : 0;
                        break;
                }    
            }
            else if (strcmp(key, "AUDIO_DIGITAL") == 0 && field < 5) 
            {
                // Parse field based on position
                switch (field) {
                    case 0:
                        btConfig.audio.audioDigital.format = str_to_int(buffer);
                        break;
                    case 1:
                        btConfig.audio.audioDigital.sampleRate = str_to_int(buffer);
                        break;
                    case 2:
                        btConfig.audio.audioDigital.param1 = str_to_int(buffer);
                        break;
                    case 3:
                        btConfig.audio.audioDigital.param2 = bin_to_dec(buffer);
                        break;
                    case 4:
                        btConfig.audio.audioDigital.param3 = bin_to_dec(buffer);
                        break;
                }    
            }
            
            field++;  
        }  
    } 
    else {   return; }

    return;
    
}

void print_all_configs() {
    // there was a case where this printed out all 0s, figure out why this would happen. might be because the call didn't actually go through- error handle that
    LOG_PRINT("audio: input:%u, output:%u\n", btConfig.audio.input, btConfig.audio.output);
    LOG_PRINT("audioAnalog: inGain:%u, outGain:%u, micBias:%u, preamp:%u\n", btConfig.audio.audioAnalog.inGain, btConfig.audio.audioAnalog.outGain, btConfig.audio.audioAnalog.micBias, btConfig.audio.audioAnalog.preAmpEnable);
    LOG_PRINT("audioDigital: format:%u, rate:%u, param1:%u, param2:%u, param3:%u\n", btConfig.audio.audioDigital.format, btConfig.audio.audioDigital.sampleRate, btConfig.audio.audioDigital.param1, btConfig.audio.audioDigital.param2, btConfig.audio.audioDigital.param3);
    LOG_PRINT("bleConfig: mtu:%u, notif:%u, priv:%u, host:%u, controller:%u, flag:%s, type:%u, address: %s\n", btConfig.bleConfig.mtu, btConfig.bleConfig.notif, btConfig.bleConfig.private, btConfig.bleConfig.host, btConfig.bleConfig.controller, btConfig.bleConfig.advertFlag, btConfig.bleConfig.advertType, btConfig.bleConfig.devAddress);
    LOG_PRINT("Device 1: name-%s connected-%u a2dp-%u v-%u avrcp-%u v-%u hfp-%u v-%u\n", btConfig.devices.devAddress[0], btConfig.devices.isConnected[0], btConfig.profileStates.a2dpState[0], btConfig.profileStates.a2dpVol[0], btConfig.profileStates.avrcpState[0], btConfig.profileStates.avrcpVol[0], btConfig.profileStates.hfpState[0], btConfig.profileStates.hfpVol[0]);
    LOG_PRINT("Device 2: name-%s connected-%u a2dp-%u v-%u avrcp-%u v-%u hfp-%u v-%u\n", btConfig.devices.devAddress[1], btConfig.devices.isConnected[1], btConfig.profileStates.a2dpState[1], btConfig.profileStates.a2dpVol[1], btConfig.profileStates.avrcpState[1], btConfig.profileStates.avrcpVol[1], btConfig.profileStates.hfpState[1], btConfig.profileStates.hfpVol[1]);
    return;
}

void btRxCallback(void *arg)
{
    if (btRxChar[0] == '\r') 
    {
        for(uint16_t i = 0; i < btLineIdx; i++)
            btRxLineBuffer[btBufferIdx][i] = btRxLine[i];
        btRxLineBuffer[btBufferIdx][btLineIdx] = '\0';
        parse_line(btRxLineBuffer[btBufferIdx]);
        btLineIdx = 0;

        if (btBufferIdx < 5)    {   btBufferIdx++;    }
        else                    {   btBufferIdx = 0;  }

        pi_uart_read_async(&btUart2, btRxChar, 1, &btWaitRxEvt);
    } 
    else {
        
        if (btLineIdx < MAX_LINE_LENGTH - 1) {
            btRxLine[btLineIdx] = btRxChar[0];
            btLineIdx++;
            pi_uart_read_async(&btUart2, btRxChar, 1, &btWaitRxEvt);
        }   
        else 
        {
            // message exceeded max line len, write an error message and reset, maybe rerequest last command?
            btLineIdx = 0; 
        }
    }
}

void btTxCallback(void *arg)
{
    return;
}

void send_cmd_no_ack(char * buffer,size_t buffer_size)
{
    pi_uart_write_async(&btUart2,buffer,buffer_size,&btWaitTxEvt);
    //pi_time_wait_us(5000000);
}

uint8_t send_cmd_ack(char * buffer,size_t buffer_size)
{
    uint8_t cpt = 0;

    while(ack == 0)
    {
        if(cpt > 10)
        {
            return 0;
        }
        else
        {
            // LOG_PRINT("%u\n", cpt);
            pi_uart_write_async(&btUart2,buffer,buffer_size,&btWaitTxEvt);
            pi_time_wait_us(1000000);
        }
        cpt++;
    }
    ack = 0;
    return 1;
}

uint8_t send_cmd_ack_retry(char * buffer,size_t buffer_size, uint8_t retries)
{
    uint8_t cpt = 1;

    while(ack == 0)
    {
        if(cpt > retries)
        {
            return 0;
        }
        else
        {
            // LOG_PRINT("w%u\n", cpt);
            pi_uart_write_async(&btUart2,buffer,buffer_size,&btWaitTxEvt);
            pi_time_wait_us(1500000);
        }
        cpt++;
    }
    ack = 0;
    return 1;
}

uint8_t send_cmd_volume(char * buffer,size_t buffer_size, uint8_t retries)
{
    uint8_t cpt = 1;

    while(ack == 0)
    {
        if(cpt > retries)
        {
            return 0;
        }
        else
        {
            // LOG_PRINT("w%u\n", cpt);
            pi_uart_write_async(&btUart2,buffer,buffer_size,&btWaitTxEvt);
            pi_time_wait_us(150000);
        }
        cpt++;
    }
    ack = 0;
    return 1;
}

uint8_t uart_init(void)
{
    pi_pad_mux_group_set(UART2_TX, PI_PAD_MUX_GROUP_UART2_TX);
    pi_pad_mux_group_set(UART2_RX, PI_PAD_MUX_GROUP_UART2_RX);
    pi_pad_function_set(UART2_TX, PI_PAD_FUNC0);
    pi_pad_function_set(UART2_RX, PI_PAD_FUNC0);  

	struct pi_uart_conf uart2Config;
	pi_uart_conf_init(&uart2Config);
	uart2Config.enable_tx = 1;
	uart2Config.enable_rx = 1;
    uart2Config.use_ctrl_flow = 0;
	uart2Config.uart_id = 2;
	uart2Config.word_size = PI_UART_WORD_SIZE_8_BITS;
	uart2Config.baudrate_bps = 9600;
	pi_open_from_conf(&btUart2, &uart2Config);

	// Trying to open the uart device
	if (pi_uart_open(&btUart2))
	{
		return -1;
	}

    pi_evt_callback_irq_init(&btWaitTxEvt, btTxCallback,NULL);
    pi_evt_callback_irq_init(&btWaitRxEvt, btRxCallback,NULL);

    pi_uart_read_async(&btUart2, btRxChar, 1, &btWaitRxEvt);
    
    return 0;
}

void rebootBt()
{
    LOG_PRINT("Reboot BT device.\n"); 
    send_cmd_ack_retry("RESET\r",6, 1);
    return;
}

BT_Power_State getBtPowerState()
{
    return btPowerState;
}

const char* getBtAddress(void)
{
    return btConfig.bleConfig.devAddress;
}

void btPower(BT_Power_State state)
{
    if (state == BT_LOW_POWER_SLEEP || state == BT_POWER_OFF)
    {
        #if defined(IS_4_3_BOARD)
            LOG_PRINT("Turn off BT device.\n"); 
            send_cmd_ack_retry("POWER OFF OFF\r", 14, 1); // POWER OFF OFF will completely shut down the module. A SYS_CTRL is then needed to Power Back up the module. 
            // We drive the SYS_CTRL pin LOW indefinitly to remain in "Power Off" State
            pi_pad_function_set(BT_WAKEUP, PI_PAD_FUNC1);
            // pull system ctrl low
            pi_gpio_flags_e sysCtrlLow = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_DOWN;
            pi_gpio_pin_configure(BT_WAKEUP, sysCtrlLow);
            btPowerState = state;
        #elif defined(IS_4_5_BOARD)
            setFxl6408PinState(BT_RST_expandGpio, FXL6408_GPIO_OUTPUT_STATE_LOW); // Pull bt reset pin low for 1.8+ seconds to power off the bt module
            pi_time_wait_us(2E6);
            setFxl6408PinState(BT_RST_expandGpio, FXL6408_GPIO_OUTPUT_STATE_HIGH); // Pull bt reset pin back high for neutral
        #else
            LOG_PRINT("Unhandled State.\n"); 
        #endif

    }
    else if (state == BT_POWER_ON)
    {
        #if defined(IS_4_3_BOARD)
            LOG_PRINT("Turn on BT device.\n");
            // Drive high to boot module, Keeping SYS_CTRL high for more than 20ms. There is no internal pull so i think down is neutral
            // q- if it remains high will it be unable to turn off? If so, need to pull it back down after confirmed reboot
            // todo- whatever the on startup message is, in resp to that need to pull this back down so it is neutral.
            pi_pad_function_set(BT_WAKEUP, PI_PAD_FUNC1);

            // pull system ctrl high
            pi_gpio_flags_e sysCtrlHigh = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
            pi_gpio_pin_configure(BT_WAKEUP, sysCtrlHigh);

            // LOG_PRINT("wait\n");
            // wait 20+ ms, pretty sure 20000 is 20 ms, add extra to ensure it is read
            pi_time_wait_us(25000);
            // LOG_PRINT("donewait\n");

            // put sys ctrl back into a neutral state
            pi_gpio_flags_e sysCtrlLow = PI_GPIO_OUTPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_DOWN;
            pi_gpio_pin_configure(BT_WAKEUP, sysCtrlLow);
            btPowerState = BT_POWER_ON;
        #elif defined(IS_4_5_BOARD)
            setFxl6408PinState(BT_RST_expandGpio, FXL6408_GPIO_OUTPUT_STATE_HIGH); // Pull bt wake high for 20ms to power on the bt module
            pi_time_wait_us(25000);
            // setFxl6408PinState(BT_RST_expandGpio, FXL6408_GPIO_OUTPUT_STATE_LOW); // Pull bt wake back down for neutral state
        #else
            LOG_PRINT("Unhandled State.\n"); 
        #endif

    }
    else
    {
        LOG_PRINT("error, invalid power state.\n");
    }
    
    return;
}

void getBtConfig()
{
    LOG_PRINT("Get config.\n"); 
    send_cmd_ack_retry("CONFIG\r",7, 1);
    // todo instead of a generic wait, make it wait till rx the final bt config line or timeout
    pi_time_wait_us(50000);
    // print_all_configs();
    return;
}

void getBtStatus()
{
    send_cmd_ack_retry("STATUS\r", 7,1);
}

uint8_t getVolume()
{
    return send_cmd_ack_retry("VOLUME\r", 7,1);
}

void changeVolume(int isVolUp)
{
    // getVolume(); // only want to request the volume if there is not an ack? otherwise it is too slow
    char volCmd[16]; // Adjust size as needed

    // add some sort of check to make sure there is a device connected and if not, return without sending volume commands.
    int volChange = 0;
    int curVol = 0;
    int maxVol = 0;

    if (btConfig.profileStates.curProfile == 3)
    {
        curVol = btConfig.profileStates.hfpVol[btConfig.devices.curDevice];   
        maxVol = 15;
        if (isVolUp)
        {
            volChange = 1;
        } 
        else 
        {
            volChange = -1;
        }
    }
    else
    {
        curVol = btConfig.profileStates.a2dpVol[btConfig.devices.curDevice];
        maxVol = 127;
        if (isVolUp)
        {
            volChange = 8;
        } 
        else 
        {
            volChange = -8;
        }
    }
        
    

    int newVol = curVol + volChange;
    if (newVol > maxVol)
        newVol = maxVol;
    else if (newVol < 0)
        newVol = 0;

    // LOG_PRINT("curVol%d newVol%d maxVol%d\n", curVol, newVol, maxVol);

    if (newVol == curVol)
    {
        return;
    }
    
    int digitCnt = 0;
    int temp = newVol;

    if (temp != 0)
    {
        while (temp > 0) {
            digitCnt++;
            temp /= 10;
        }
    }
    else
    {
        digitCnt = 1;
    }
    
    // LOG_PRINT("cnt: %d\n", digitCnt);
    int cmdLen = 11 + digitCnt;

    // Format the string and save it to volCmd
    snprintf(volCmd, cmdLen+1, "VOLUME %d%d %d\r", btConfig.devices.curDevice+1, btConfig.profileStates.curProfile, newVol);
    // LOG_PRINT("%c  %c%c %c%c%c\n", volCmd[0], volCmd[7], volCmd[8], volCmd[10], volCmd[11], volCmd[12]);
    // LOG_PRINT("vol\n");
    send_cmd_volume(volCmd, cmdLen, 1);
    // send_cmd_ack_retry("VOLUME 11 68\r", 13, 1);
}

void acceptCall(int deviceNum)
{
    // LOG_PRINT("Accept Call %u.\n", deviceNum); 
    switch (deviceNum)
    {
    case 1:
        send_cmd_ack_retry("CALL 13 ANSWER\r",15, 1);
        break;
    case 2:
        send_cmd_ack_retry("CALL 23 ANSWER\r",15, 1);
        break;
    case 3:
        send_cmd_ack_retry("CALL 33 ANSWER\r",15, 1);
        break;
    default:
        break;
    }
    // LOG_PRINT("waiting\n");
    // pi_time_wait_us(50000);
    // print_all_configs();
    // todo: maybe after this is answered I could do a wait and then do a status call to check if the call was answered.
    // todo: also need to make sure that all of the acks are responded to.
    return;
}

void btButton()
{
    // this could possibly result in a race condition were two of the devices are getting a call at the same time? 
    if (btConfig.profileStates.hfpState[0] == HFP_Incoming)
    {
        acceptCall(1);
    }
    else if (btConfig.profileStates.hfpState[1] == HFP_Incoming)
    {
        acceptCall(2);
    }
    else if (btConfig.profileStates.hfpState[2] == HFP_Incoming)
    {
        acceptCall(3);
    }
    else
    {
        // LOG_PRINT("states: %d %d %d\n", btConfig.profileStates.hfpState[0], btConfig.profileStates.hfpState[1], btConfig.profileStates.hfpState[2]);
        // LOG_PRINT("Pair bluetooth mode!\n");
        rebootBt();
    }
}

void renameBt()
{
    LOG_PRINT("Rename device.\n"); 
    send_cmd_ack("SET NAME=EC1 #09\r",18);
    // pi_time_wait_us(1000000);
    send_cmd_ack("SET NAME_BCAST=EC1 #09\r",24);
    pi_time_wait_us(10000);
    send_cmd_ack("SET NAME_SHORT=EC1 #09\r",24);
    pi_time_wait_us(10000);

    if(!send_cmd_ack("WRITE\r",6))     {        LOG_PRINT("BT:WRITE ERROR\n");        pmsis_exit(-1);    }
    // LOG_PRINT("BT: WRITE OK \n");
    pi_time_wait_us(10000);

    // reboot to use the new settings
    send_cmd_ack("RESET\r",6);
    pi_time_wait_us(300000);
    return;
}

uint8_t playTone()
{
    LOG_PRINT("Tone.\n"); 
    #ifdef BT_OFF
        return 0;
    #else 
        return send_cmd_ack_retry("TONE TE 150 V 135 N D5 L 96 D 65 TN E5 L 96 TN F5 L 96 TN G5 L 96 TN A6 L 96 TN B6 L 96 TN C6 L 96 TN D6 L 96 TN E6 L 96\r", 121, 10);
    #endif
}

uint8_t playToneDown()
{
    #ifdef BT_OFF
        return 0;
    #else 
        return send_cmd_ack_retry("TONE TE 150 V 135 N E6 L 96 D 65 TN D6 L 96 TN C6 L 96 TN B6 L 96 TN A6 L 96 TN G5 L 96 TN F5 L 96 TN E5 L 96 TN D5 L 96\r", 121, 10);
    #endif
}

void analogSettings()
{
    send_cmd_ack_retry("SET AUDIO_ANALOG=22 15 0 OFF\r",29, 10);

    if(!send_cmd_ack("WRITE\r",6))     {        LOG_PRINT("BT:WRITE ERROR\n");        pmsis_exit(-1);    }
    LOG_PRINT("BT: WRITE OK \n");

    return;
}

void startBt()
{
    LOG_PRINT("Init Bt\n");
    uart_init();
    // renameBt();
    btPowerState = BT_POWER_ON; // might even want to make it so that any time it rx a bt message this is set to on bc it cant send messages if its off, might protect againts edge cases?
}

void getBtSettings()
{
    getBtStatus();
    getBtConfig();
    getVolume();
}

void wait_for_connection(uint8_t mode)
{
    while(ack == 0)
    {   
        // could add a pi_gpio_pin_toggle();
        pi_time_wait_us(200000);
    }
    ack = 0;
}

void connect_to(char * adress)
{
    //send_cmd_no_ack("LIST\r",5);
    //pi_time_wait_us(1000000);

    LOG_PRINT("GAP9:OPEN AGHFP \n");
    send_cmd_no_ack("OPEN F8C3CC235A7F A2DP\r",23);
    wait_for_connection(0);

    //pi_time_wait_us(4000000);
    // send_cmd_no_ack("CALL 12 INCOMING\r",17);
}
#endif