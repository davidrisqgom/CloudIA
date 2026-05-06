[🇪🇸 Leer en Español](README.es.md)

# CloudIA

**Author:** David Rísquez Gómez

## 🚀 1. Introduction

**CloudIA** is a robotic entity designed to merge cloud-based Artificial Intelligence with physical presence and interaction. Formally, the goal of this project is to create a voice assistant powered by modern Artificial Intelligence models that also functions as a smart speaker.

The entire system is driven by an ESP32 microcontroller, capable of connecting to complex APIs, handling data streaming, running WiFi and Bluetooth protocols, and coordinating interactive hardware in real time without compromising memory or user experience.

Unlike a standard commercial speaker, CloudIA has been designed with a special focus on physical visual expressiveness, allowing users to interpret its mood and responses. Furthermore, all components have been integrated into a body inspired by Eve from the movie *Wall-E*.

## ⚙️ 2. Hardware Architecture

The brain of the system is an **ESP32-WROOM-D** board, selected for its Dual-Core architecture, which is essential for handling network processing (WiFi/Bluetooth), audio reading, and visual animations in parallel. The board is connected to an expansion base to simplify wiring.

CloudIA's "senses" are divided into the following components:
*   🕹️ **Control Input:** Momentary push button with an integrated RGB ring. Configured on pin 19 using the ESP32's internal `INPUT_PULLDOWN` resistor to avoid external resistors.
*   🎤 **Hearing (Microphone):** INMP441 omnidirectional module, connected via the I2S bus to leverage Direct Memory Access (DMA) and prevent CPU blocking.
*   🔊 **Voice (Speaker):** MAX98357A amplifier (also via I2S bus), connected to a small speaker for text-to-speech output and music playback.
*   📺 **Facial Expression:** GC9A01 round TFT display controlled via SPI bus.
*   🤖 **Gestural Expression:** SG90 servo motor (PWM controlled) that allows the robot to rotate its head from side to side.

![CloudIA Circuit Schematic](images/circuit.png)

## 💻 3. Software Architecture: RTOS and Class Documentation

To maximize readability, modularity, and decoupling, the software architecture leverages Object-Oriented Programming principles in C++. Instead of developing the project in a single monolithic file, a manager-based pattern was implemented. Each component interacts exclusively with the manager responsible for its behavior, ensuring complete encapsulation.

The system is governed by **FreeRTOS**, dividing the workload into three parallel tasks pinned to Core 1, leaving Core 0 free for the WiFi stack. Each task was assigned specific RAM memory and priority based on its critical role in the system.

| Task | Priority (FreeRTOS) | Allocated Memory | Description |
| :--: | :--: | :--: | :-- |
| **`taskControl`** | High (3) | 8 KB | Directs the execution flow, performs state changes, and makes cognitive decisions. Orchestrates the managers to achieve system operation. |
| **`taskWiFi`** | Medium (AI Mode only - 2) | 8 KB | Ensures a persistent WiFi connection by evaluating the network state every second. |
| **`aestheticTask`** | High (2) | 4 KB | Updates the display and moves the servo smoothly in accordance with the current mood (AI Mode) or playback state (Bluetooth Mode). |

### 📂 Main Class Documentation (Managers)
*   🔘 **`InputManager`**: Encapsulates button input reading. Uses the *OneButton* library to register single, double, triple clicks, and long presses without blocking the code. Translates user actions into state change requests for the main control loop.
*   🎭 **`VisualOutputs`**: The graphical and physical "soul" of the robot. Manages the TFT display, RGB button colors, and servo PWM. Contains the vital `generateMoodPose()` function, which translates a psychological emotion into physical variables (eyelid opening level, pupil position, blink speed, and neck movement).
*   🎧 **`AudioManager`**: Encapsulates low-level I2S bus configuration. Reads the INMP441 audio buffer using DMA descriptors (`readMic()`) and handles the logic to decode real-time MP3 streams for the MAX98357A amplifier (`playMP3Stream()`).
*   📡 **`NetworkManager`**: Abstracts the WiFi connection setup. Deploys a custom Captive Portal (HTML/CSS) if known networks are unavailable, allowing the user to enter credentials via mobile. Handles automatic reconnection to known networks.
*   ☁️ **`DeepgramClient`**: Client dedicated to cloud audio services. Features two main functions: `listen()` (opens a bidirectional WebSocket sending raw audio stream) and `speak()` (performs an HTTPS request to receive streaming TTS audio).
*   🧠 **`LLMClient`**: Manages cognitive logic by interacting with the Groq API (Llama-3.1 LLM). Sends the transcribed message preceded by a *System Prompt*, forcing the AI to return a strict **JSON** object containing a response and an emotion tag (e.g., HAPPY, ANGRY, SAD).
*   📶 **`BluetoothManager`**: Uses the *BluetoothA2DPSink* library to transform CloudIA into a commercial audio player. Detects asynchronous events via *callbacks* (playback started/paused) to trigger the visual graphic equalizer.

![CloudIA Class Diagram](diagrams/class_diagram.png)

## 🔄 4. Use Cases and State Machine

From a global perspective, CloudIA operates as a Finite State Machine (FSM). This allows the system to react to successful interactions while maintaining a deterministic fallback protocol for connection errors. The system transitions between three primary modes: `STANDBY`, `AI MODE`, and `BLUETOOTH MODE`.

### 💤 4.1. STANDBY Mode
A low-power state where maximum hardware components are disabled. The screen draws dimmed closed eyes, the RGB button is turned off, and the servo is detached. Network and audio protocols are deactivated, dedicating resources exclusively to detecting a wake-up command (button held for >1 second).

### 🤖 4.2. AI Mode
The primary interaction state requiring a WiFi connection for external APIs. In this mode, CloudIA rests in `READY` state awaiting a button press. Upon detecting a long press, it transitions to the audio connection phase (`CONNECTING_STT`), visually reflected by orange eyes. Once the connection is established and ready to listen, it switches to `LISTENING`, indicated by green eyes and a screen equalizer. When the button is released, the text is processed (`PROCESSING`) under a purple aura, and it answers in `SPEAKING` state according to the detected emotion.

To prevent the system from crashing due to unexpected errors, an `ERROR` state was modeled. The FSM handles the following exceptions:

*   🌐 **Missing Network (Captive Portal):** If the system cannot find a saved network upon boot, it avoids infinite scanning by creating its own Access Point (`CAPTIVE_PORTAL`). The screen instructs the user to connect to the robot's network and enter credentials via mobile.
*   ⚠️ **Transcription Failure or Silence:** If the user holds the button without speaking, or if a network drop corrupts the Deepgram WebSocket, the *Speech-to-Text* process returns an empty string.
*   🚑 **Recovery from `ERROR`:** If an empty transcription or critical disconnection is detected, the flow shifts to `ERROR`. The screen displays "X" shaped eyes and the LED ring turns red. After a 3-second safety delay to alert the user, the system auto-resets back to `READY`, prepared for a new attempt.

![CloudIA Captive Portal](images/captive_portal.png)

### 🎵 4.3. BLUETOOTH Mode
CloudIA waits in a pairing phase (`BT_PAIRING`) until linked with a device, transitioning to `BT_CONNECTED`. When the device plays audio, it shifts to the active state (`BT_PLAYING`).

Like AI Mode, this environment features background surveillance. If the user pauses the music, the system instantly reverts to `BT_CONNECTED`. If the Bluetooth connection is lost, the control task forces a transition back to the pairing phase, ensuring CloudIA becomes visible again for new connections.

### 🗺️ State Diagram (UML)

![CloudIA State Diagram](diagrams/use_case.png)

## 🧠 5. AI Mode: Cognitive Pipeline & Emotional Management

This mode encompasses CloudIA's core behavior. The listening, reasoning, and speaking processes are completely encapsulated in a cloud communication *pipeline* divided into three highly optimized phases.

![AI Mode Pipeline](images/pipeline.png)

### 🎙️ 5.1. Capture & Transcription Phase
By holding down the main button, `InputManager` triggers a state change to `CONNECTING_STT`. The main loop uses `DeepgramClient` to open a secure **WebSocket** (WSS) tunnel with Deepgram.

Once established, it shifts to `LISTENING`:
1. `AudioManager` enters a loop, reading the INMP441 microphone data via I2S in small chunks.
2. These audio fragments are continuously streamed to Deepgram using the *Nova-2* model.
3. Releasing the button sends a JSON control message (`{"type": "CloseStream"}`) to cleanly close the audio flow.
4. Partial transcriptions are received via an asynchronous *callback*, eventually concatenating the final user *String*.

### 🤔 5.2. Cognitive & Emotion Detection Phase
With the text captured, the FSM advances to `PROCESSING`, transferring responsibility to `LLMClient`. This class makes an HTTPS POST request to the Groq API for ultra-low latency inference using **Llama-3.1-8b-instant**.

To give CloudIA a personality, the request injects a *System Prompt*. Crucially, it enforces a strict output format: `{"respuesta": "text", "emocion": "TAG"}`.

Upon receiving the Groq response, the text and emotion values are parsed. The text is passed to the next phase, while the global variable `volatile mood_t current_mood` is updated. Mapped emotions include: `NEUTRAL, HAPPY, SAD, THOUGHTFUL, DENIAL, ANGRY, SURPRISED, and NERVOUS`.

### 🎭 5.3. Synthesis & Physical Reaction Phase
The text is sent to Deepgram's *Text-to-Speech* API (*Aura* model) requesting MP3 encoding. To avoid latency, the ESP32 doesn't wait to download the full file. A wrapper class (`AudioFileSourceWiFiStream`) catches audio fragments from the network stream and feeds them directly to the MP3 decoder (`AudioGeneratorMP3`), playing sound instantly.

Upon decoding the first audio frame, a callback switches the state to `SPEAKING`, prompting `aestheticTask` to animate the robot's mouth synchronously with the sound. Concurrently, the `generateMoodPose()` function applies parameters based on the current mood:

| Dynamic Parameter | Applicable Function(s) | Behavior Example |
| :--- | :--- | :--- |
| 👄 **Mouth Opening** (`mouth_opening`) | `speakingActions()` | More closed for `SAD`, randomly wider for the rest. |
| 🔄 **Neck Angle** (`target_servo_angle`) | `generateMoodPose()`, `speakingActions()` | 135º (looking away) for `THOUGHTFUL`, mathematical sine oscillation for `DENIAL`. |
| 👀 **Pupil Direction** (`eye_offsetX`, `eye_offsetY`) | `generateMoodPose()`, `drawEyes()` | Rapid random twitches for `NERVOUS`, fixed shift matching the neck for `SAD`. |
| 😑 **Eyelid Opening** (`lidTop`) | `generateMoodPose()`, `drawEyes()` | Closed (frowning) in `ANGRY`, fully open in `SURPRISED`. |
| ⚡ **Gestural Speed** (`speakingSpeed`) | `generateMoodPose()`, `speakingActions()` | Slow (400ms) in `SAD`, frantic (50ms) in `NERVOUS`. |
| ⭕ **Aura Color** (`aura_color`) | `setAura()` | Draws a TFT perimeter circle colored according to the mood. |

![CloudIA Mood Palette](images/moods.png)

The result is a surprisingly realistic illusion of consciousness, where a low-cost microcontroller responds to human conversations with gestures, fluid voice, and real-time mood swings.

## 📱 6. Bluetooth Mode (Speaker)

This mode disables cognitive processing, transforming CloudIA into a wireless speaker. Although protocol decoding is delegated to the *BluetoothA2DPSink* library, continuous playback monitoring provides real-time visual feedback.

Upon booting this mode, `BluetoothManager` configures the A2DP receiver. Crucially, the audio flow is explicitly routed to I2S Port 1, avoiding hardware collisions with the microphone on Port 0. The device broadcasts itself as "ClaudIA Speaker".

Visual behavior adapts dynamically based on the FSM:
1. **`BT_PAIRING`:** No connected device. Waiting for a pair. Shows searching blue eyes, blinking Bluetooth logo, and blue RGB pulses.
2. **`BT_CONNECTED`:** Device linked successfully but not playing audio. Shows static blue logo, centered gaze, and solid blue LED ring.
3. **`BT_PLAYING`:** Audio is flowing. Replaces the face with a 6-bar graphic equalizer and injects random "dancing" neck movements (80º-100º).

If the device stops emitting sound, the machine reverts to `BT_CONNECTED`, stopping the servo and restoring the face to the screen within seconds.

## 🛠️ 7. Encountered Problems and Solutions

Developing heavily loaded tasks on an embedded system with limited resources presented several architectural challenges. Here are the most critical obstacles and the solutions implemented to overcome them:

| Problem | System Impact | Implemented Solution |
| :--- | :--- | :--- |
| 💥 **RAM Limit (Incompatible Modes)** | A2DP Bluetooth decoding (~150KB) and WiFi SSL certs (~100KB) exceeded available RAM, causing *Kernel Panics* if active simultaneously. | **Clean Invisible Reboot:** The state is saved to Flash memory (`Preferences`) and the board reboots when switching modes, starting with the required modules and 100% available RAM. |
| 🔀 **I2S Port Collision** | The microphone, amplifier, and Bluetooth library all tried to hijack I2S Port 0, blocking the audio. | **Hardware Reassignment:** Forced the microphone to operate on I2S-0 and routed the rest of the audio outputs (MP3/Bluetooth) to I2S-1. |
| ⏳ **TTS Audio File Collapse** | Downloading the full MP3 response saturated memory and caused huge latency spikes. | **On-The-Fly Streaming:** Created `AudioFileSourceWiFiStream` to intercept the network stream and feed small fragments directly to the hardware decoder. |
| 📉 **Transcription Noise (TTS)** | The I2S DMA retained ambient noise prior to the button press, confusing the STT model. | **Buffer Flush:** Implemented `clearMicBuffer()` to read and discard acoustic "garbage" right before opening the WebSocket connection. |
| 🧊 **Visual Animation Freezing** | Blocking waits from web requests or timeouts froze the servo movements and eye blinking. | **Independent Task Extraction:** Isolated the graphics logic into `aestheticTask`, communicated via independent volatile variables. |
| 📡 **STT/TTS WiFi Instability** | The WiFi connection is critical for bidirectional microphone streaming with Deepgram, causing crashes upon failure. | **Core Isolation:** Pinned `NetworkManager` execution to Core 0 and reduced memory fragmentation by adjusting buffers to 8KB. |

Although this last problem is mitigated by the adopted solution, the hardware limitations of the ESP32 prevent guaranteeing audio streaming stability during network micro-drops exceeding 400-500 milliseconds.

## 🎥 8. Demo Video

[Demo Video Link](https://youtu.be/vz4JjznC-dE)

## 🔌 9. Project Components (BOM)

| Component | Description | Estimated Cost (€) |
| :--- | :--- | :--- |
| **ESP32-WROOM-D + Expansion Board** | Dual-Core dev board with WiFi/BT | €5.37 |
| **GC9A01** | 1.28" Circular TFT Display (SPI) | €2.36 |
| **INMP441** | Omnidirectional I2S Microphone | €1.46 |
| **MAX98357A** | I2S Audio Amplifier Module | €1.16 |
| **3W Magnetic Speaker** | Generic 4-ohm speaker | €2.71 |
| **SG90 Servo** | 180º micro servo motor | €1.86 |
| **RGB LED Button** | Momentary push button with backlight | €2.01 |
| **3D Material (PLA)** | ~50 meters of grey PLA filament | ~€3.00 |
| **Misc** | Wires, mini-breadboard | ~€1.00 |
| **TOTAL** | | **~ €20.93** |