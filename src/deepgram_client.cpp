#include "deepgram_client.h"
#include "secrets.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "states.h"

DeepgramClient* global_dg_client = nullptr;

extern volatile system_state_t state;

void globalWebSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
    if (global_dg_client) global_dg_client->handleWebSocketEvent(type, payload, length);
}

void DeepgramClient::handleWebSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
    switch(type) {
        case WStype_DISCONNECTED:
            is_websocket_connected = false; break;
        case WStype_CONNECTED:
            is_websocket_connected = true; break;
        case WStype_TEXT: {
            JsonDocument doc; 
            if (deserializeJson(doc, payload)) return;
            if (doc["is_final"] == true) {
                const char* transcript = doc["channel"]["alternatives"][0]["transcript"];
                if (transcript && strlen(transcript) > 0) {
                    if (final_transcript.length() > 0) final_transcript += " ";
                    final_transcript += String(transcript);
                }
                if (is_waiting_for_text) is_waiting_for_text = false; 
            }
            break;
        }
    }
}

String DeepgramClient::listen(AudioManager& audio, std::function<bool()> condition) {
    final_transcript = "";
    is_websocket_connected = false;
    global_dg_client = this; // Enlazamos el callback

    String authHeader = String("Authorization: ") + DEEPGRAM_STT_API_KEY;
    webSocket.setExtraHeaders(authHeader.c_str());
    webSocket.beginSSL("api.deepgram.com", 443, "/v1/listen?encoding=linear16&sample_rate=16000&channels=1&language=es&model=nova-2&smart_format=true");
    webSocket.onEvent(globalWebSocketEvent);

    unsigned long start_attempt = millis();
    while(!is_websocket_connected && millis() - start_attempt < 5000) {
        webSocket.loop();
        vTaskDelay(pdMS_TO_TICKS(10));
        if (!condition()) break;
    }

    if (is_websocket_connected) {
        // When the WebSocket is open
        state = LISTENING; 
        audio.clearMicBuffer(); 
        
        int16_t i2s_buffer[256]; 
        
        while(condition()) { // While the button is still pressed
            size_t bytes_read = audio.readMic(i2s_buffer, sizeof(i2s_buffer));
            if (bytes_read > 0) webSocket.sendBIN((uint8_t*)i2s_buffer, bytes_read);
            webSocket.loop(); 
        }

        // Close WebSocket
        webSocket.sendTXT("{\"type\": \"CloseStream\"}");
        is_waiting_for_text = true;
        start_attempt = millis();
        
        while(is_waiting_for_text && millis() - start_attempt < 8000) {
            webSocket.loop();
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
    
    webSocket.disconnect();
    return final_transcript;
}

void DeepgramClient::speak(String text, AudioManager& audio, std::function<void()> onStart) {
    WiFiClientSecure client;
    client.setInsecure(); 
    HTTPClient http;
    http.useHTTP10(true);
    
    String url = "https://api.deepgram.com/v1/speak?model=aura-2-agustina-es&encoding=mp3";
    http.begin(client, url);
    
    String tokenStr = String(DEEPGRAM_STT_API_KEY);
    if (!tokenStr.startsWith("Token ")) tokenStr = "Token " + tokenStr;
    http.addHeader("Authorization", tokenStr); 
    http.addHeader("Content-Type", "application/json");

    JsonDocument doc; doc["text"] = text;
    String requestBody; serializeJson(doc, requestBody);

    int httpCode = http.POST(requestBody);

    if (httpCode == 200) {
        audio.playMP3Stream(http.getStreamPtr(), onStart);
    } else {
        Serial.printf("❌ Deepgram TTS ERROR: %d\n", httpCode);
    }
    http.end();
}