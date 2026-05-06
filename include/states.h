#ifndef STATES_H
#define STATES_H

typedef enum {
    STANDBY, 
    WIFI_CONNECTING, 
    CAPTIVE_PORTAL, 
    READY, 
    CONNECTING_STT, 
    LISTENING, 
    PROCESSING, 
    SPEAKING, 
    ERROR,
    BT_PAIRING,
    BT_CONNECTED,
    BT_PLAYING,
    OFF // Null value for this enum
} system_state_t;

typedef enum { 
    NEUTRO,
    FELIZ, 
    TRISTE, 
    PENSATIVO,
    NEGACION,
    ENFADADO,
    SORPRENDIDO,
    NERVIOSO
} mood_t;

#endif