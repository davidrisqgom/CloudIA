#ifndef BLUETOOTH_MANAGER_H
#define BLUETOOTH_MANAGER_H

#include "BluetoothA2DPSink.h"
#include "states.h"

class BluetoothManager {
public:
    void start(const char* name);
    void stop();
    bool isPlaying();
    void disconnect();
    bool isConnected();
private:
    BluetoothA2DPSink a2dp_sink;
};

#endif