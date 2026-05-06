#include "input_manager.h"

static system_state_t current_st;
static system_state_t target_st;
static bool button_is_held = false;

OneButton button(BUTTON_PIN, true);

void InputManager::handleClick() {
    Serial.println("👆 Simple Click 👆");
}

void InputManager::handleDoubleClick() {
    if (current_st < BT_PAIRING) target_st = BT_PAIRING;
    else if (current_st >= BT_PAIRING) target_st = WIFI_CONNECTING;
}

void InputManager::handleMultiClick() {
    if (button.getNumberClicks() == 3) {
        Serial.println("🖐️ Triple Click 👆");
        target_st = STANDBY;
    }
}

void InputManager::handleLongPressStart() {
    button_is_held = true;
    if (current_st == STANDBY) {
        target_st = WIFI_CONNECTING;
    } else if (current_st == READY) {
        target_st = CONNECTING_STT;
    }
}

void InputManager::handleLongPressStop() {
    button_is_held = false;
}

void InputManager::setUp() {
    button.setPressMs(1000); 
    button.setClickMs(400); 
    button.attachClick(handleClick);
    button.attachDoubleClick(handleDoubleClick);
    button.attachMultiClick(handleMultiClick);
    button.attachLongPressStart(handleLongPressStart);
    button.attachLongPressStop(handleLongPressStop);
    button.reset();
}

system_state_t InputManager::update(system_state_t current_state) {
    current_st = current_state; 
    target_st = current_state; 

    button.tick();

    return target_st;
}

bool InputManager::isLongPressed() {
    return button_is_held;
}