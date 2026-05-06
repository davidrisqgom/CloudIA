#include "bluetooth_manager.h"

extern volatile system_state_t state;

void BluetoothManager::start(const char* name) {
    a2dp_sink.set_i2s_port(I2S_NUM_1);

    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_SPK_BCLK,
        .ws_io_num = I2S_SPK_LRC,
        .data_out_num = I2S_SPK_DIN,
        .data_in_num = I2S_PIN_NO_CHANGE
    };

    a2dp_sink.set_pin_config(pin_config);

    a2dp_sink.start("ClaudIA Speaker");
    a2dp_sink.set_volume(100);

}

void BluetoothManager::stop() {
    a2dp_sink.disconnect();
    a2dp_sink.end(true); 
}

bool BluetoothManager::isPlaying() {
    return (a2dp_sink.get_audio_state() == ESP_A2D_AUDIO_STATE_STARTED);
}

void BluetoothManager::disconnect() {
    a2dp_sink.disconnect();
}

bool BluetoothManager::isConnected() {
    return (a2dp_sink.get_connection_state() == ESP_A2D_CONNECTION_STATE_CONNECTED);
}