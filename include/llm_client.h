#ifndef LLM_CLIENT_H
#define LLM_CLIENT_H

#include <Arduino.h>
#include "states.h"

class LLMClient {
public:
    String ask(String userInput, volatile mood_t &current_mood);

private:
    mood_t parseEmotion(const char* emotionText);
};

#endif