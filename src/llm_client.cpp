#include "llm_client.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include "secrets.h"

mood_t LLMClient::parseEmotion(const char* emotionText) {
    if (emotionText == nullptr) return NEUTRO;
    if (strcmp(emotionText, "FELIZ") == 0) return FELIZ;
    if (strcmp(emotionText, "TRISTE") == 0) return TRISTE;
    if (strcmp(emotionText, "PENSATIVO") == 0) return PENSATIVO;
    if (strcmp(emotionText, "NEGACION") == 0) return NEGACION;
    if (strcmp(emotionText, "ENFADADO") == 0) return ENFADADO;
    if (strcmp(emotionText, "SORPRENDIDO") == 0) return SORPRENDIDO;
    if (strcmp(emotionText, "NERVIOSO") == 0) return NERVIOSO;
    return NEUTRO;
}

String LLMClient::ask(String userInput, volatile mood_t &current_mood) {
    if (WiFi.status() != WL_CONNECTED) return "Error: Sin conexión a Internet.";

    HTTPClient http;
    http.begin("https://api.groq.com/openai/v1/chat/completions");
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", "Bearer " + String(GROQ_API_KEY));

    JsonDocument doc;
    doc["model"] = "llama-3.1-8b-instant";
    
    JsonArray messages = doc["messages"].to<JsonArray>();
    
    JsonObject systemMessage = messages.add<JsonObject>();
    systemMessage["role"] = "system";
    systemMessage["content"] = "Eres CloudIA (pronunciado Claudia), un robot asistente amigable que nace como un proyecto universitario del alumno de Informática + Matemáticas David. "
                               "El usuario te habla a través de un micrófono, por lo que puede haber errores fonéticos en la transcripción, pero ten en cuenta el contexto en el que estás creada. "
                               "Tus respuestas no han de pasar los 2000 caracteres. Sé natural y conversacional, pero procura tomar la emoción más adecuada para cada query. "
                               "IMPORTANTE: Devuelve tu respuesta ÚNICAMENTE en formato JSON válido con esta estructura: "
                               "{\"respuesta\": \"tu texto aquí\", \"emocion\": \"FELIZ/NEUTRO/PENSATIVO/TRISTE/NEGACION/ENFADADO/SORPRENDIDO/NERVIOSO\"}";

    JsonObject userMessage = messages.add<JsonObject>();
    userMessage["role"] = "user";
    userMessage["content"] = userInput;

    doc["response_format"]["type"] = "json_object"; 

    String requestBody;
    serializeJson(doc, requestBody);

    int httpResponseCode = http.POST(requestBody);
    String llm_response_text = "Error de comunicación";

    if (httpResponseCode == 200) {
        String response = http.getString();
        
        JsonDocument responseDoc;
        deserializeJson(responseDoc, response);
        const char* content = responseDoc["choices"][0]["message"]["content"];
        
        JsonDocument innerDoc;
        deserializeJson(innerDoc, content);
        
        const char* texto_respuesta = innerDoc["respuesta"];
        const char* emocion = innerDoc["emocion"]; 

        // Update current emotion
        current_mood = parseEmotion(emocion);
        
        if (texto_respuesta) {
            llm_response_text = String(texto_respuesta);
            Serial.printf("\n🤖 [EMOCIÓN DETECTADA]: %s\n", emocion ? emocion : "desconocida");
        }
    } else {
        Serial.printf("Error LLM HTTP: %d\n", httpResponseCode);
        Serial.println(http.getString());
    }
    
    http.end();
    return llm_response_text;
}