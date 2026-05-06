#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

#include <Arduino.h>
#include <OneButton.h>
#include "states.h"

class InputManager {
public:
    void setUp();
    system_state_t update(system_state_t current_state);
    bool isLongPressed();

private:
    static void handleClick();
    static void handleDoubleClick();
    static void handleMultiClick();
    static void handleLongPressStart();
    static void handleLongPressStop();
};

#endif