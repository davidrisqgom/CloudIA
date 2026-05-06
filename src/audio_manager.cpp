#include "audio_manager.h"
#include "secrets.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "AudioOutputI2S.h"
#include "AudioGeneratorMP3.h"
#include "AudioFileSource.h"
#include "AudioFileSourceBuffer.h"

// MP3 reproducer objects
AudioGeneratorMP3 *mp3 = NULL;
AudioOutputI2S *out = NULL;
AudioFileSource *file = NULL;
AudioFileSourceBuffer *buff = NULL;

// PRIVATE CLASS TO TRANSFORM THE STREAM INTO AN AUDIO
class AudioFileSourceWiFiStream : public AudioFileSource {
private:
    WiFiClient *client;
public:
    AudioFileSourceWiFiStream(WiFiClient *c) { client = c; }
    virtual ~AudioFileSourceWiFiStream() {}
    virtual bool isOpen() override { return client && client->connected(); }
    virtual uint32_t getSize() override { return 0; }
    virtual uint32_t getPos() override { return 0; }
    virtual bool seek(int32_t pos, int dir) override { return false; } 
    virtual bool close() override { return true; }
    
    virtual uint32_t read(void *data, uint32_t len) override {
        if (!client) return 0;
        unsigned long timeout = millis();
        while (!client->available() && client->connected() && (millis() - timeout < 2000)) {
            vTaskDelay(pdMS_TO_TICKS(2));
        }
        if (client->available()) {
            return client->read((uint8_t*)data, len);
        }
        return 0; 
    }
};

void AudioManager::setUp() {
    setupI2SMic();
    setupI2SSpeaker();
}

void AudioManager::setupI2SMic() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 16,
        .dma_buf_len = 512,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_MIC_SCK,
        .ws_io_num = I2S_MIC_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_MIC_SD
    };

    i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_PORT, &pin_config);
    Serial.println("✅ Micrófono I2S Configurado a 16kHz");
}

void AudioManager::setupI2SSpeaker() {
    out = new AudioOutputI2S(1); 
    out->SetPinout(I2S_SPK_BCLK, I2S_SPK_LRC, I2S_SPK_DIN);
    out->SetOutputModeMono(true);
    out->SetGain(3.5); 
    
    mp3 = new AudioGeneratorMP3();
    Serial.println("✅ Altavoz I2S Configurado (Modo MP3 Nativo)");
}

size_t AudioManager::readMic(int16_t* buffer, size_t buffer_size) {
    size_t bytes_read = 0;
    i2s_read(I2S_PORT, buffer, buffer_size, &bytes_read, pdMS_TO_TICKS(100));
    return bytes_read;
}

void AudioManager::clearMicBuffer() {
    size_t bytes_read = 0;
    int16_t dummy[256];
    // Read with max speen (0 delay) all the old audio to discard it
    while (i2s_read(I2S_PORT, dummy, sizeof(dummy), &bytes_read, 0) == ESP_OK && bytes_read > 0) {}
}

void AudioManager::playMP3Stream(WiFiClient* stream, std::function<void()> onStart) {
    if (!stream) return;
    
    // Stream conversor to a format that the mp3 library can use
    file = new AudioFileSourceWiFiStream(stream);
    buff = new AudioFileSourceBuffer(file, 8192); 
    
    Serial.println("▶️ Playing the received response");
    mp3->begin(buff, out);

    bool first_frame_played = false;

    while (mp3->isRunning()) {
        if (!mp3->loop()) {
            mp3->stop();
        } else {
            // When the first noise is made
            if (!first_frame_played) {
                if (onStart) onStart(); // Tell the screen to show the mouth
                first_frame_played = true;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1)); 
    }
    
    if (buff) { buff->close(); delete buff; buff = NULL; }
    if (file) { file->close(); delete file; file = NULL; }
}

void AudioManager::releaseSpeaker() {
    if (mp3 && mp3->isRunning()) {
        mp3->stop();
    }
    if (out) {
        out->stop();
    }
    
    i2s_driver_uninstall(I2S_NUM_1);
    
    Serial.println("🔄 Speaker hardware unabled 🔄");
}

void AudioManager::takeSpeaker() {
    if (out) {
        out->SetPinout(I2S_SPK_BCLK, I2S_SPK_LRC, I2S_SPK_DIN);
    }
    Serial.println("🔄 Speaker hardware enabled 🔄");
}