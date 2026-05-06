#ifndef DEEPGRAM_CLIENT_H
#define DEEPGRAM_CLIENT_H

#include <Arduino.h>
#include <WebSocketsClient.h>
#include <functional>
#include "audio_manager.h"

class DeepgramClient {
public:
    String listen(AudioManager& audio, std::function<bool()> condition);

    void speak(String text, AudioManager& audio, std::function<void()> onStart = nullptr);

    void handleWebSocketEvent(WStype_t type, uint8_t * payload, size_t length);

private:
    WebSocketsClient webSocket;
    volatile bool is_websocket_connected = false;
    volatile bool is_waiting_for_text = false;
    String final_transcript = "";
};

#endif