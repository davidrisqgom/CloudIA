#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <Arduino.h>
#include <driver/i2s.h>
#include <WiFiClient.h>
#include <functional>

class AudioManager {
public:
    void setUp();
    void playMP3Stream(WiFiClient* stream, std::function<void()> onStart = nullptr);
    size_t readMic(int16_t* buffer, size_t buffer_size);
    void clearMicBuffer();
    void releaseSpeaker();
    void takeSpeaker();

private:
    void setupI2SMic();
    void setupI2SSpeaker();
};

#endif