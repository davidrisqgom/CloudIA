#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <Arduino.h>
#include <WiFiManager.h>
#include "states.h"

class NetworkManager {
public:
    void setUp();
    void update();

private:
    WiFiManager wm;
    static void apCallback(WiFiManager *myWiFiManager); 
};

#endif