






#include "network_manager.h"
#include <esp_wifi.h>

extern volatile system_state_t state;

void NetworkManager::apCallback(WiFiManager *myWiFiManager) {
    Serial.println("WiFi was not found. Entering Captive Portal...");
    state = CAPTIVE_PORTAL;
}

void NetworkManager::setUp() {
    Serial.println("Starting WiFi manager");

    wm.setCustomHeadElement(
        "<style>"
        /* General Style and Container */
        "body { background-color: #0f172a; font-family: 'Segoe UI', sans-serif; color: #f8fafc; }"
        ".wrap { max-width: 420px; margin: 40px auto; padding: 25px; background: #1e293b; border-radius: 20px; box-shadow: 0 10px 25px rgba(0,0,0,0.5); border: 1px solid #334155; }"
        
        /* Fancy CloudIA Title */
        ".wrap::before { "
        "  content: 'CloudIA'; "
        "  display: block; text-align: center; font-size: 32px; font-weight: 800; letter-spacing: 2px; margin-bottom: 20px; "
        "  background: linear-gradient(90deg, #38bdf8, #818cf8); -webkit-background-clip: text; -webkit-text-fill-color: transparent; "
        "}"
        
        /* White WIFIs text */
        "div a, .msg, .msg a { color: #f8fafc !important; text-decoration: none; font-weight: 500; }"
        "div a:hover { color: #38bdf8 !important; }" 
        ".q { color: #f8fafc !important; }" 
        "div[id^='w'] { border-bottom: 1px solid #334155; padding: 10px 0; }"
        
        /* Modern buttons */
        "button { background: linear-gradient(90deg, #0284c7, #4f46e5) !important; border: none !important; border-radius: 12px !important; padding: 12px !important; font-weight: 600 !important; color: white !important; cursor: pointer; }"
        "button:hover { transform: scale(1.02); box-shadow: 0 5px 15px rgba(56, 189, 248, 0.4); }"
        
        /* Text inputs */
        "input { background: #0f172a !important; border: 1px solid #475569 !important; color: white !important; border-radius: 10px !important; padding: 8px !important; margin-top: 5px; }"
        
        "h1 { display: none; } header { border: none; } .msg { border-radius: 10px; padding: 10px; margin-bottom: 10px; }"
        "</style>"
    );

    wm.setAPCallback(apCallback);
    wm.setConnectTimeout(30);

    std::vector<const char *> menu = {"wifi", "exit"};
    wm.setMenu(menu);
    wm.setClass("invert");

    WiFi.setAutoReconnect(true);

    //wm.resetSettings(); // Only for tests
}

void NetworkManager::update() {
    if (state == WIFI_CONNECTING) {
        bool connected = wm.autoConnect("CloudIA WiFi Manager"); // Blocking action
        
        if (connected) {
            Serial.println("\n--- CLOUDIA IS CONNECTED! ---");
            Serial.print("IP: "); Serial.println(WiFi.localIP());
            esp_wifi_set_ps(WIFI_PS_NONE);
            state = READY; 
        } else {
            Serial.println("Connection fail. Retrying...");
            vTaskDelay(pdMS_TO_TICKS(TIME_TO_TURN_ON));
        }
    } 
    else if (state == READY) { // Monitor the WiFi to ensure there is always connection
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("WiFi connection lost! Reconnecting...");
            state = WIFI_CONNECTING;
        }
    }
}

