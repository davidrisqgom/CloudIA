#include "visual_outputs.h"

#define EYE_WIDTH 44
#define EYE_HEIGHT 44
#define EYE_BASE_HEIGHT 70 

#define LEFT_EYE_X_BEGGINING 55
#define RIGHT_EYE_X_BEGGINING 141

void VisualOutputs::drawEyes(eye_type_t type, int offsetX, int offsetY, int lidTop, int lidBottom, uint32_t pupilColor) {
    tft.fillRect(30, 69, 180, 50, TFT_BLACK);

    switch(type) {
        case NORMAL: {
            tft.fillRect(LEFT_EYE_X_BEGGINING, EYE_BASE_HEIGHT, EYE_WIDTH, EYE_HEIGHT, TFT_WHITE);
            tft.fillRect(RIGHT_EYE_X_BEGGINING, EYE_BASE_HEIGHT, EYE_WIDTH, EYE_HEIGHT, TFT_WHITE);

            int pupW = 18;
            int pxL = LEFT_EYE_X_BEGGINING + 13 + offsetX;
            int pxR = RIGHT_EYE_X_BEGGINING + 13 + offsetX;
            int py = EYE_BASE_HEIGHT + 13 + offsetY;

            tft.fillRect(pxL, py, pupW, pupW, pupilColor);
            tft.fillRect(pxR, py, pupW, pupW, pupilColor);

            int shineS = 6;
            tft.fillRect(pxL + 2, py + 2, shineS, shineS, TFT_WHITE);
            tft.fillRect(pxR + 2, py + 2, shineS, shineS, TFT_WHITE);

            if (lidTop > 0) {
                tft.fillRect(LEFT_EYE_X_BEGGINING, EYE_BASE_HEIGHT, EYE_WIDTH, lidTop, TFT_BLACK);
                tft.fillRect(RIGHT_EYE_X_BEGGINING, EYE_BASE_HEIGHT, EYE_WIDTH, lidTop, TFT_BLACK);
            }
            if (lidBottom > 0) {
                tft.fillRect(LEFT_EYE_X_BEGGINING, EYE_BASE_HEIGHT + EYE_HEIGHT - lidBottom, EYE_WIDTH, lidBottom, TFT_BLACK);
                tft.fillRect(RIGHT_EYE_X_BEGGINING, EYE_BASE_HEIGHT + EYE_HEIGHT - lidBottom, EYE_WIDTH, lidBottom, TFT_BLACK);
            }
            break;
        }
        case CLOSED: {
            tft.fillRect(LEFT_EYE_X_BEGGINING, EYE_BASE_HEIGHT + 20, EYE_WIDTH, 6, TFT_DARKGREY);
            tft.fillRect(RIGHT_EYE_X_BEGGINING, EYE_BASE_HEIGHT + 20, EYE_WIDTH, 6, TFT_DARKGREY);
            break;
        }
        case CROSS:{
            int eY = 75; 
            int p = 8;   
            for(int i = 0; i < 5; i++) {
                tft.fillRect(LEFT_EYE_X_BEGGINING + (i*p), eY + (i*p), p, p, TFT_RED); 
                tft.fillRect(RIGHT_EYE_X_BEGGINING + (i*p), eY + (i*p), p, p, TFT_RED); 
                tft.fillRect(LEFT_EYE_X_BEGGINING + 32 - (i*p), eY + (i*p), p, p, TFT_RED);
                tft.fillRect(RIGHT_EYE_X_BEGGINING + 32 - (i*p), eY + (i*p), p, p, TFT_RED);
            }
            break;
        }
    }
}

VisualOutputs::Pose VisualOutputs::generateMoodPose(mood_t mood) {
    // Default values
    Pose pose = {0, 0, 0, 120}; 

    if (mood == NEUTRO) {
        target_servo_angle = 90; 
        if (random(10) > 4) { 
            pose.eye_offsetX = random(-4, 5); 
            pose.eye_offsetY = random(-2, 3);
        }
    } 
    else if (mood == FELIZ) {
        target_servo_angle = 90; 
        pose.eye_offsetX = random(-6, 7); 
        pose.eye_offsetY = random(-8, -2); 
        pose.speakingSpeed = 100; 
    } 
    else if (mood == TRISTE) {
        target_servo_angle = 60; // Turns the head to one side to avoid visual contact
        pose.eye_offsetX = -4;   // Moves the eyes towards the same side
        pose.eye_offsetY = random(6, 12);
        pose.lidTop = 20; 
        pose.speakingSpeed = 400; 
    } 
    else if (mood == PENSATIVO) {
        target_servo_angle = 135; // Looks to the infinite
        if (random(10) > 2) {
            pose.eye_offsetX = 12; 
            pose.eye_offsetY = -10; 
        }
        pose.lidTop = 5; 
        pose.speakingSpeed = 250; 
    }
    else if (mood == NEGACION) {
        target_servo_angle = 90;
        pose.eye_offsetX = 0; 
        pose.eye_offsetY = 0; 
        pose.lidTop = 8; 
        pose.speakingSpeed = 150;
    }
    else if (mood == ENFADADO) {
        target_servo_angle = 90; // Straght anger forward look
        pose.eye_offsetX = random(-2, 3); 
        pose.eye_offsetY = random(-2, 2); 
        pose.lidTop = 25; // Almost closed eyes
        pose.speakingSpeed = 80; 
    }
    else if (mood == SORPRENDIDO) {
        target_servo_angle = 90; 
        pose.eye_offsetX = 0; 
        pose.eye_offsetY = -5; 
        pose.lidTop = 0; // Huge eyes
        pose.speakingSpeed = 300; 
    }
    else if (mood == NERVIOSO) {
        target_servo_angle = 90;
        pose.eye_offsetX = random(-15, 16); 
        pose.eye_offsetY = random(-15, 16); 
        pose.lidTop = random(0, 10); 
        pose.speakingSpeed = 50; 
    }
    
    return pose;
}

void VisualOutputs::setupRGBButton() {
    ledcSetup(0, 5000, 8);
    ledcSetup(1, 5000, 8);
    ledcSetup(2, 5000, 8);
    ledcAttachPin(BUTTON_LED_R, 0);
    ledcAttachPin(BUTTON_LED_G, 1);
    ledcAttachPin(BUTTON_LED_B, 2);
}

void VisualOutputs::setupServo(int start_angle){
    ESP32PWM::allocateTimer(3);
    headServo.setPeriodHertz(50); 
    headServo.attach(SERVO_PIN, 500, 2400);
    
    headServo.write(start_angle); 
    current_servo_angle = start_angle;
    target_servo_angle = start_angle;
}

void VisualOutputs::setButtonColor(int r, int g, int b) {
    ledcWrite(0, r); 
    ledcWrite(1, g); 
    ledcWrite(2, b); 
}

void VisualOutputs::setUp(int initial_angle){
    setupRGBButton();
    tft.init();
    tft.setRotation(0);
    tft.fillScreen(TFT_BLACK);
    setupServo(initial_angle); 
}

void VisualOutputs::update(system_state_t state, mood_t mood){
    unsigned long current_time = millis();

    if(state != last_state){
        tft.fillScreen(TFT_BLACK);
        last_state = state;
        last_change = 0;
        last_change_2 = 0;
        last_cycle = 0;
        new_state = true;
    }

    switch(state){
        case STANDBY: standByActions(current_time); break;
        case WIFI_CONNECTING: wifiConnectingActions(current_time); break;
        case CAPTIVE_PORTAL: captivePortalActions(current_time); break;
        case READY: readyActions(current_time, mood); break;
        case CONNECTING_STT: connectingSTTActions(current_time); break;
        case LISTENING: listeningActions(current_time); break;
        case PROCESSING: processingActions(current_time); break;
        case SPEAKING: speakingActions(current_time, mood); break;
        case BT_PAIRING: btPairingActions(current_time); break;
        case BT_CONNECTED: btConnectedActions(current_time); break;
        case BT_PLAYING: btPlayingActions(current_time); break;
        case ERROR: errorActions(current_time); break;
    }

    // Process to ensure the head movement is clean
    if (current_time - last_servo_update > 15) { 
        if (current_servo_angle < target_servo_angle) {
            current_servo_angle++;
            headServo.write(current_servo_angle);
        } else if (current_servo_angle > target_servo_angle) {
            current_servo_angle--;
            headServo.write(current_servo_angle);
        }
        last_servo_update = current_time;
    }

    if(state == READY || state == LISTENING || state == PROCESSING || state == SPEAKING){
        setAura(mood);
    }

    new_state = false;
}

void VisualOutputs::standByActions(unsigned long current_time){
    if(new_state){
        drawEyes(CLOSED, 0, 0, 0, 0);
        setButtonColor(0,0,0);
        target_servo_angle = 45;
    }
}

void VisualOutputs::wifiConnectingActions(unsigned long current_time){
    if (current_time - last_change > 1000) {
        int look = random(0, 5); 
        int offsetX = 0, offsetY = 0;
        if (look == 0) offsetX = -8;       
        else if (look == 1) offsetX = 8;   
        else if (look == 2) offsetY = -3;  
        else if (look == 3) offsetY = 6;   

        drawEyes(NORMAL, offsetX, offsetY, 18, 0);
        last_change = current_time;
    }

    if (current_time - last_change_2 > 600) { 
        last_cycle = (last_cycle + 1) % 5;
        int c1 = (last_cycle >= 1 && last_cycle <= 3) ? TFT_WHITE : TFT_DARKGREY;
        int c2 = (last_cycle >= 2 && last_cycle <= 3) ? TFT_WHITE : TFT_DARKGREY;
        int c3 = (last_cycle == 3) ? TFT_WHITE : TFT_DARKGREY;

        tft.fillRoundRect(105, 45, 6, 10, 3, c1); 
        tft.fillRoundRect(117, 35, 6, 20, 3, c2); 
        tft.fillRoundRect(129, 25, 6, 30, 3, c3); 
        last_change_2 = current_time;
    }

    // Led flashes
    if ((current_time / 300) % 2 == 0) setButtonColor(0, 0, 200);
    else setButtonColor(0, 0, 0);
}

void VisualOutputs::captivePortalActions(unsigned long current_time){
    if(new_state){
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString("Unete al Wi-Fi:", 120, 155);
        tft.setTextColor(TFT_ORANGE);
        tft.setTextSize(3);
        tft.drawString("CloudIA", 120, 185);
    }

    if (current_time - last_change > 2000) { 
        drawEyes(CLOSED, 0, 0, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(150)); 
        drawEyes(NORMAL, 0, 12, 0, 0); 
        last_change = current_time;
    }

    // LED: Flashes
    if ((current_time / 500) % 2 == 0) setButtonColor(255, 100, 0);
    else setButtonColor(0, 0, 0);
}

void VisualOutputs::readyActions(unsigned long current_time, mood_t mood){
    if(new_state){
        last_pose = generateMoodPose(mood);
        drawEyes(NORMAL, last_pose.eye_offsetX, last_pose.eye_offsetY, last_pose.lidTop, 0);
    }

    int blinking_time = (mood == TRISTE) ? 6000 : ((mood == FELIZ) ? 2500 : 4000);
    int movement_time = (mood == PENSATIVO) ? 3500 : ((mood == FELIZ) ? 1200 : 2000);

    if(current_time - last_change > movement_time){
        last_pose = generateMoodPose(mood);
        drawEyes(NORMAL, last_pose.eye_offsetX, last_pose.eye_offsetY, last_pose.lidTop, 0);
        last_change = current_time;
        target_servo_angle = 90 + (last_pose.eye_offsetX * 3);
    }

    if(current_time - last_change_2 > blinking_time){
        drawEyes(CLOSED, 0, 0, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(150)); 
        drawEyes(NORMAL, last_pose.eye_offsetX, last_pose.eye_offsetY, last_pose.lidTop, 0);
        last_change_2 = current_time;
    }

    // LED: Smooth breathing
    int breath = (current_time / 15) % 220; 
    if (breath > 110) breath = 220 - breath; 
    setButtonColor(0, breath/4, breath);
}

void VisualOutputs::connectingSTTActions(unsigned long current_time){
    if(new_state){
        drawEyes(NORMAL, 0, -10, 0, 0, TFT_ORANGE);
        setButtonColor(255, 255, 0);
    }

    if (current_time - last_change > 300) { 
        last_cycle = (last_cycle + 1) % 4;
        tft.fillRect(100, 170, 8, 8, (last_cycle >= 1) ? TFT_ORANGE : TFT_DARKGREY);
        tft.fillRect(116, 170, 8, 8, (last_cycle >= 2) ? TFT_ORANGE : TFT_DARKGREY);
        tft.fillRect(132, 170, 8, 8, (last_cycle >= 3) ? TFT_ORANGE : TFT_DARKGREY);
        last_change = current_time;
    }
}

void VisualOutputs::listeningActions(unsigned long current_time){
    if(new_state){
        drawEyes(NORMAL, 0, 0, 0, 0, TFT_GREEN);
        setButtonColor(0, 255, 0); 
        target_servo_angle = 90;
    }

    if (current_time - last_change > 100) { 
        int numBars = 5;
        int barW = 16;  
        int gap = 5;    
        int eqX = 70;   
        int eqY = 180;  
        
        tft.fillRect(60, 130, 120, 55, TFT_BLACK);

        for (int i = 0; i < numBars; i++) {
            int h = random(1, 5) * 10; 
            tft.fillRect(eqX + (i * (barW + gap)), eqY - h, barW, h, TFT_GREEN);
        }
        last_change = current_time;
    }
}

void VisualOutputs::processingActions(unsigned long current_time){
    if (current_time - last_change > 200) {
        last_cycle = (last_cycle + 1) % 4;
        drawEyes(NORMAL, 8, -8, 0, 0, TFT_PURPLE);

        int cx = 114; 
        int cy = 160; 
        int s = 12;   
        
        tft.fillRect(cx - s, cy - s, s * 3, s * 3, TFT_BLACK); 

        if (last_cycle == 0) tft.fillRect(cx, cy - s, s, s, TFT_PURPLE);      
        else if (last_cycle == 1) tft.fillRect(cx + s, cy, s, s, TFT_PURPLE); 
        else if (last_cycle == 2) tft.fillRect(cx, cy + s, s, s, TFT_PURPLE); 
        else if (last_cycle == 3) tft.fillRect(cx - s, cy, s, s, TFT_PURPLE); 

        last_change = current_time;
    }

    // LED: Purple blinking
    if ((current_time / 150) % 2 == 0) setButtonColor(128, 0, 128);
    else setButtonColor(30, 0, 30);
}

void VisualOutputs::speakingActions(unsigned long current_time, mood_t mood){
    if(new_state){
        last_pose = generateMoodPose(mood);
    }

    if (mood == NEGACION) {
        // Wide side to side oscilation
        target_servo_angle = 90 + (sin(current_time / 200.0) * 25);
    } 
    else if (mood == NERVIOSO) {
        // Short and quick movements
        target_servo_angle = 90 + (sin(current_time / 30.0) * 5);
    }

    int mouth_opening = (mood == TRISTE) ? 2 : 3; 

    if (current_time - last_change > last_pose.speakingSpeed) { 
        drawEyes(NORMAL, last_pose.eye_offsetX, last_pose.eye_offsetY, last_pose.lidTop, 0, TFT_BLACK);

        int mX = 80;  
        int mY = 160; 
        int mW = 80;  

        tft.fillRect(mX, 130, mW, 45, TFT_BLACK);

        int apertura = random(0, mouth_opening);
        
        if (apertura == 0) {
            tft.fillRect(mX + 10, mY, mW - 20, 6, TFT_RED); 
        } 
        else if (apertura == 1) {
            tft.fillRect(mX, mY - 8, mW, 16, TFT_RED); 
        } 
        else {
            tft.fillRect(mX, mY - 15, mW, 30, TFT_RED); 
        }

        last_change = current_time;
    }

    // LED: Quick breathing
    int breath = (current_time / 5) % 400; 
    if (breath > 200) breath = 400 - breath; 
    setButtonColor(0, breath + 50, breath + 50); 
}

void VisualOutputs::errorActions(unsigned long current_time){
    if(new_state){
        drawEyes(CROSS, 0, 0, 0, 0);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(TFT_RED);
        tft.setTextSize(2);
        tft.drawString("Error de conexion", 120, 140);
        setButtonColor(255, 0, 0); 
    }

    if (current_time - last_change > 800) { 
        last_cycle = (last_cycle + 1) % 2;
        
        tft.setTextDatum(MC_DATUM);
        tft.setTextSize(1); 
        
        if (last_cycle == 0) {
            tft.setTextColor(TFT_WHITE, TFT_BLACK);
            tft.drawString("Pulsa el boton para reintentar", 120, 175);
        } else {
            tft.fillRect(0, 165, 240, 20, TFT_BLACK); 
        }
        
        last_change = current_time;
    }
}

void VisualOutputs::drawBluetoothLogo(int x, int y, uint16_t color) {
    tft.drawLine(x, y, x, y + 30, color);      
    tft.drawLine(x, y, x + 10, y + 7, color);      
    tft.drawLine(x + 10, y + 7, x - 10, y + 22, color);
    tft.drawLine(x - 10, y + 7, x + 10, y + 22, color); 
    tft.drawLine(x + 10, y + 22, x, y + 30, color);
}

void VisualOutputs::btPairingActions(unsigned long current_time) {
    if (current_time - last_change > 1000) {
        int look = random(0, 3);
        int offsetX = (look == 0) ? -6 : (look == 1 ? 6 : 0);
        drawEyes(NORMAL, offsetX, 0, 15, 0, TFT_BLUE);
        last_change = current_time;
    }

    // Logo blinking
    if (current_time - last_change_2 > 500) {
        last_cycle = !last_cycle;
        uint16_t color = last_cycle ? TFT_BLUE : TFT_DARKGREY;
        drawBluetoothLogo(120, 25, color);
        last_change_2 = current_time;
    }
    setButtonColor(0, 0, (current_time / 200 % 2 == 0) ? 255 : 0);
}

void VisualOutputs::btConnectedActions(unsigned long current_time) {
    if (new_state) {
        drawEyes(NORMAL, 0, 0, 0, 0, TFT_BLUE);
        drawBluetoothLogo(120, 25, TFT_BLUE);
        setButtonColor(0, 0, 255); // Azul fijo
        target_servo_angle = 90;
    }
}

void VisualOutputs::btPlayingActions(unsigned long current_time) {
    // Music graphic ecualizator
    if (current_time - last_change > 150) {
        tft.fillRect(60, 140, 120, 40, TFT_BLACK);
        for (int i = 0; i < 6; i++) {
            int h = random(5, 35);
            tft.fillRect(70 + (i * 18), 180 - h, 12, h, TFT_BLUE);
        }
        last_change = current_time;
        
        // Bailar: Mover el servo rítmicamente
        if (random(10) > 7) target_servo_angle = random(80, 101);
    }
}

void VisualOutputs::setAura(mood_t mood){
    uint16_t aura_color = TFT_BLACK;
    
    if (mood == FELIZ) aura_color = TFT_GREEN;
    else if (mood == TRISTE) aura_color = TFT_BLUE;
    else if (mood == PENSATIVO) aura_color = TFT_PURPLE;
    else if (mood == NEGACION) aura_color = TFT_ORANGE;
    else if (mood == ENFADADO) aura_color = TFT_RED;
    else if (mood == SORPRENDIDO) aura_color = TFT_YELLOW;
    else if (mood == NERVIOSO) aura_color = TFT_MAGENTA;

    if (aura_color != TFT_BLACK) {
        for (int i = 0; i < 3; i++) {
            tft.drawCircle(120, 120, 119 - i, aura_color); 
        }
    }
}