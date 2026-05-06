#ifndef VISUAL_OUTPUTS_H
#define VISUAL_OUTPUTS_H

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <ESP32Servo.h>
#include "states.h"

typedef enum { 
    NORMAL, 
    CLOSED, 
    CROSS 
} eye_type_t;

class VisualOutputs {
public:
    void setUp(int initial_angle);
    void update(system_state_t state, mood_t mood);
    int getCurrentAngle() { return current_servo_angle; }

private:
    TFT_eSPI tft = TFT_eSPI();;
    system_state_t last_state = OFF;
    unsigned long last_change = 0;
    unsigned long last_change_2 = 0;
    bool new_state = true;
    unsigned int last_cycle = 0;
    struct Pose {
        int eye_offsetX;
        int eye_offsetY;
        int lidTop;
        int speakingSpeed;
    };
    Pose last_pose = {0,0,0,120};
    /*SERVO*/
    Servo headServo;
    int current_servo_angle = 90;
    int target_servo_angle = 90;
    unsigned long last_servo_update = 0;


    void setupRGBButton();
    void setupServo(int start_angle);
    void setButtonColor(int r, int g, int b);
    void drawEyes(eye_type_t type, int offsetX, int offsetY, int lidTop, int lidBottom, uint32_t pupilColor = TFT_BLACK);
    void drawBluetoothLogo(int x, int y, uint16_t color);
    Pose generateMoodPose(mood_t mood);

    void standByActions(unsigned long current_time);
    void wifiConnectingActions(unsigned long current_time);
    void captivePortalActions(unsigned long current_time);
    void readyActions(unsigned long current_time, mood_t mood);
    void connectingSTTActions(unsigned long current_time);
    void listeningActions(unsigned long current_time);
    void processingActions(unsigned long current_time);
    void speakingActions(unsigned long current_time, mood_t mood);
    void errorActions(unsigned long current_time);
    void btPairingActions(unsigned long current_time);
    void btConnectedActions(unsigned long current_time);
    void btPlayingActions(unsigned long current_time);
    void setAura(mood_t mood);
};

#endif