/*
 * ***
 * SPDX-FileCopyrightText: 2026 Stagelab Coop SCCL
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileContributor: Ion Reguera <ion@stagelab.coop>
 * ***
 */
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
// Stage Lab MTC Master Class header file
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
#ifndef MTCMASTER_CLASS_H_INCLUDED
#define MTCMASTER_CLASS_H_INCLUDED

#include <vector>
#include <chrono>
#include <iostream>
#include <fstream>
#include <thread>
#include <sys/time.h>
#include <sys/resource.h>
#include <mutex>
#include <iomanip>
#include <cstring>
#include <cerrno>
#include <pthread.h>
#include "rtmidi/RtMidi.h"

using namespace std;

enum MidiStatusCodes
{
    MIDI_STATUS_UNKNOWN           = 0x00,

    // channel voice messages
    MIDI_STATUS_NOTE_OFF          = 0x80,
    MIDI_STATUS_NOTE_ON           = 0x90,
    MIDI_STATUS_CONTROL_CHANGE    = 0xB0,
    MIDI_STATUS_PROGRAM_CHANGE    = 0xC0,
    MIDI_STATUS_PITCH_BEND        = 0xE0,
    MIDI_STATUS_AFTERTOUCH        = 0xD0, // aka channel pressure
    MIDI_STATUS_POLY_AFTERTOUCH   = 0xA0, // aka key pressure

    // system messages
    MIDI_STATUS_SYSEX             = 0xF0,
    MIDI_STATUS_TIME_CODE         = 0xF1,
    MIDI_STATUS_SONG_POS_POINTER  = 0xF2,
    MIDI_STATUS_SONG_SELECT       = 0xF3,
    MIDI_STATUS_TUNE_REQUEST      = 0xF6,
    MIDI_STATUS_SYSEX_END         = 0xF7,
    MIDI_STATUS_TIME_CLOCK        = 0xF8,
    MIDI_STATUS_START             = 0xFA,
    MIDI_STATUS_CONTINUE          = 0xFB,
    MIDI_STATUS_STOP              = 0xFC,
    MIDI_STATUS_ACTIVE_SENSING    = 0xFE,
    MIDI_STATUS_SYSTEM_RESET      = 0xFF
};

enum FrameRate
{
    FR_24 = 24,
    FR_25 = 25,
    FR_29 = 29,
    FR_30 = 30
}; // Frame rate constants

class MtcMaster : public RtMidiOut
{
    //////////////////////////////////////////
    public:
    //////////////////////////////////////////

    //////////////////////////////////////////
    // Constructors and destructors
    MtcMaster(RtMidi::Api api = LINUX_ALSA,
             const string& clientName = "MtcMaster",
             // const string& portName = "MTCPort",
             FrameRate setUpFR = FR_25);

    ~MtcMaster(void);
    //////////////////////////////////////////

    //////////////////////////////////////////
    // Member variables
    vector<unsigned char> mtcTimeVector; // MTC Time char vector
    static unsigned short instanceCount; // Static counter of number of instances of the class

    //////////////////////////////////////////
    // Member methods
    // settleDelay: 4ms pause after the full frame to let devices seek. true for
    // seeks (setTime, play-start); false for the periodic network resync (where
    // a 4ms hitch would disrupt the very next quarter-frame's cadence).
    void sendMtcPosition(bool settleDelay = true);
    // openPort, but a connection that another program already made is accepted.
    void connectPort(unsigned int portNumber, const string& portName);
    void play();
    void pause();
    void stop();
    void setTime(uint64_t nanos);
    uint64_t getTime(void);
    void fillMtcTimeVector(uint64_t nanos);
    string mtcTimeVectorString(void);
    string getApiString(void);

    inline bool getPlaying(void) { return playing; }
    inline void setPlaying(bool status) { playing = status; }
    inline FrameRate getFrameRate(void) { return currentFrameRate; }
    void setFrameRate(FrameRate FR);  // Also updates frameFreqNanos + currentFRBits
    inline uint64_t getMtcTime (void) { return mtcTime; };
    void subtractNanos(const uint64_t diff);
    void addNanos(const uint64_t diff);

    // Network resync: set interval for periodic full frame messages (in frames).
    // Recommended 50 frames (2 s at 25fps) for network transport (rtpmidid).
    // Set 0 to disable.
    inline void setFullFrameResyncInterval(unsigned int frames) { fullFrameResyncInterval = frames; }
    inline unsigned int getFullFrameResyncInterval(void) { return fullFrameResyncInterval; }

    //////////////////////////////////////////
    private:
    //////////////////////////////////////////

    //////////////////////////////////////////
    // Private variables
    const string alsaClientName;
    uint64_t mtcTime;               // MTC time in nanoseconds
    FrameRate currentFrameRate;     // Current Frame Rate
    unsigned char currentFRBits;    // Current Time code bits for MTC messages
    uint64_t frameFreqNanos;        // Frame period in nanoseconds (precise per frame rate)
    static std::mutex mtx;          // Mutex to lock the threaded function
    static bool playing;            // Flag to know if the object is playing

    // Network resync: send periodic full frame messages (default every 2 s =
    // 50 frames at 25fps). Set 0 to disable.
    unsigned int fullFrameResyncInterval = 50;  // in frames
    unsigned int framesSinceLastFullFrame = 0;

    //////////////////////////////////////////
    // Logging. logStream points at logFileStream when /run/log is writable,
    // else at std::cerr (journald) so SCHED_RR / timing diagnostics survive
    // when the engine (running as cuems) cannot open the root-owned log file.
    std::ofstream logFileStream;
    std::ostream* logStream = nullptr;

    void logTime(void);
    
    //////////////////////////////////////////
    // Private methods
    void threadedMethod(void);
    void setScheduling(std::thread &th, int policy, int priority);
};

#endif // MTCMASTER_CLASS_H_INCLUDED
