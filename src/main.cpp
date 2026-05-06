#include <Arduino.h>
#include "secrets.h" // API keys
#include <driver/i2s.h>
#include <ArduinoJson.h>
#include "states.h"
#include "network_manager.h"
#include "deepgram_client.h"
#include "llm_client.h"
#include "audio_manager.h"
#include "visual_outputs.h"
#include "input_manager.h"
#include "bluetooth_manager.h"
#include <Preferences.h>

// Function headers
void taskControl(void *pvParameters);
void taskWiFi(void *pvParameters);
void webSocketEvent(WStype_t type, uint8_t * payload, size_t length);
void taskMicrophone(void *pvParameters);

volatile system_state_t state = STANDBY;
volatile mood_t mood = NEUTRO;

Preferences preferences;
VisualOutputs visualOutputs;
AudioManager audioManager;
DeepgramClient deepgram;
NetworkManager networkManager;
LLMClient brain;
InputManager inputManager;
BluetoothManager bluetoothManager;

void taskControl(void *pvParameters) {
    // Variable local para detectar cuándo cambiamos de estado
    system_state_t prev_state = state;

    for(;;) {
        // Get the requested state in function of the last button interaction
        system_state_t requested_state = inputManager.update(state); 

        // Determine if the user requested a change of mode
        if (requested_state != state) {
            
            // Cut BT connection if CloudIA was in BT mode
            if (requested_state == STANDBY && state >= BT_PAIRING) {
                bluetoothManager.disconnect();
            }
            
            // Wake up from standby
            else if (requested_state == WIFI_CONNECTING && state == STANDBY) {
                int saved_mode = preferences.getInt("mode", 0);
                if (saved_mode == 1) {
                    requested_state = BT_PAIRING;
                }
            }

            state = requested_state;
        }

        // Determine if the user requested a change of mode
        if (state != prev_state) { // Change from IA to BLUETOOTH
            if (state == BT_PAIRING && prev_state < BT_PAIRING) {
                Serial.println("🔄CHANGING TO BLUETOOTH MODE🔄");
                preferences.putInt("mode", 1); 
                preferences.putInt("angle", visualOutputs.getCurrentAngle()); 
                vTaskDelay(pdMS_TO_TICKS(300));
                ESP.restart(); 
            } 
            else if (state == WIFI_CONNECTING && prev_state >= BT_PAIRING) { // Change from BLUETOOTH to IA
                Serial.println("🔄CHANGING TO IA MODE MODE🔄");
                preferences.putInt("mode", 0); 
                preferences.putInt("angle", visualOutputs.getCurrentAngle()); 
                bluetoothManager.stop(); 
                vTaskDelay(pdMS_TO_TICKS(500));
                ESP.restart(); 
            }
            
            prev_state = state; 
        }

        // BLUETOOTH SURVEILANCE
        if (state >= BT_PAIRING) {
            
            bool device_connected = bluetoothManager.isConnected();
            bool sounds_something = bluetoothManager.isPlaying();

            if (!device_connected) {
                if (state != BT_PAIRING) {
                    state = BT_PAIRING; // Go to PAIRING to connect with a device
                }
            } else {
                if (sounds_something) {
                    if (state != BT_PLAYING) {
                        state = BT_PLAYING; // Go to PLAYING to show sound bars
                    }
                } else {
                    if (state != BT_CONNECTED) {
                        state = BT_CONNECTED;
                    }
                }
            }
        }

        // IA MODE
        if (state == CONNECTING_STT) {

            // Listen
            String transcription = deepgram.listen(audioManager, []() {
                inputManager.update(state);
                return inputManager.isLongPressed(); 
            });

            // Think
            if (transcription.length() > 0) {
                Serial.print("\n➡️ STT Understood: " + transcription);
                
                state = PROCESSING;
                String ia_answer = brain.ask(transcription, mood);

                // Answer
                deepgram.speak(ia_answer, audioManager, []() {
                    state = SPEAKING; // To ensure it only moves the mouth when something sounds
                });
            } else {
                Serial.println("\n❌ERROR: WiFi error or CloudIA did not hear you❌");
                state = ERROR;
                vTaskDelay(pdMS_TO_TICKS(3000)); // Time to read the error
            }

            state = READY;
        }

        vTaskDelay(pdMS_TO_TICKS(10)); 
    }
}

void taskWiFi(void *pvParameters) {
    for(;;) {
        networkManager.update();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void aestheticTask(void *pvParameters) {
    for(;;) {
        visualOutputs.update(state, mood);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void setup() {
    Serial.begin(115200);

    preferences.begin("cloudia", false); 
    int boot_mode = preferences.getInt("mode", 0);
    int saved_angle = preferences.getInt("angle", 90);

    visualOutputs.setUp(saved_angle); // Set the servo to the last registered angle
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    inputManager.setUp();

    // Setup for depending on the last active mode
    if (boot_mode == 0) {
        audioManager.setUp(); 
        networkManager.setUp();
        state = WIFI_CONNECTING;
    } else {
        state = BT_PAIRING;
        bluetoothManager.start("CloudIA Speaker"); 
    }

    // Parallel tasks
    xTaskCreatePinnedToCore(taskControl, "ControlTask", 8192, NULL, 3, NULL, 1);
    if (boot_mode == 0) {
        xTaskCreatePinnedToCore(taskWiFi, "WiFiTask", 8192, NULL, 2, NULL, 1);
    }
    xTaskCreatePinnedToCore(aestheticTask, "AestheticsTask", 4096, NULL, 2, NULL, 1);
}

void loop() {
  // Empty loop
}