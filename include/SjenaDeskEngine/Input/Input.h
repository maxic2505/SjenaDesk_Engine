#pragma once

#include "SjenaDeskEngine/Graphics/Graphics.h"
#include "SjenaDeskEngine/Input/KeyLayout.h"
#include "SjenaDeskEngine/Math/Vector.h"
#include <stdio.h>

#define SJENADESK_INPUT_LIB 1

#ifdef __linux__
#include <linux/input.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#ifdef _WIN32
#include <Windows.h>
#endif

#ifdef __cplusplus
extern "C"{
#endif

// DEVICE
typedef struct SjenaKeyboard{
    SjenaKeyMask pressed_keys;
    SjenaKeyMask held_keys;
    #ifdef __cplusplus
    /* Sjena/Input/Keyboard:
         - Checks if "code" is being held and returns false(0) if not.
         - Multiple Keys inside the parameter "code" act like OR.
    */
    unsigned char get_key(const SjenaKeyCode code);

    /* Sjena/Input/Keyboard:
        - Checks if "code" is pressed and returns false(0) if not.
        - Multiple Keys inside the parameter "code" act like OR.
    */
    unsigned char get_key_down(const SjenaKeyCode code);

    // Sjena/Input/Keyboard: Sets "code" to "state".
    void set_key(const SjenaKeyCode code, const unsigned char state);

    // Sjena/Input/Keyboard: Sets "code" to (is Pressed).
    void set_key_down(const SjenaKeyCode code);

    // Sjena/Input/Keyboard: Handles the Keys.
    void callback(SjenaKeyCode code, int value);
    #endif
}SjenaKeyboard;

/* Sjena / Input / Keyboard:
    - Checks if "code" is being held and returns false(0) if not.
    - Multiple Keys inside the parameter "code" act like OR.
    - Returns false(0) if pointer is missing.
*/
unsigned char sjena_keyboard_get_key(SjenaKeyboard* keyboard, const SjenaKeyCode code);

/* Sjena/Input/Keyboard:
    - Checks if "code" is pressed and returns false(0) if not.
    - Multiple Keys inside the parameter "code" act like OR.
    - Returns false(0) if pointer is missing.
*/
unsigned char sjena_keyboard_get_key_down(SjenaKeyboard* keyboard, const SjenaKeyCode code);

// Sjena/Input/Keyboard: Sets "code" to "state".
void sjena_keyboard_set_key(SjenaKeyboard* keyboard, const SjenaKeyCode code, const unsigned char state);

// Sjena/Input/Keyboard: Sets "code" to (is Pressed).
void sjena_keyboard_set_key_down(SjenaKeyboard* keyboard, const SjenaKeyCode code);

// Sjena/Input/Keyboard: Handles the Keys.
void sjena_keyboard_callback(SjenaKeyboard* keyboard, SjenaKeyCode code, int value);


// TODO: Mouse.events struct own name with Mask at end
typedef struct SjenaMouse{
    iVec2 position;
    iVec2 acceleration;
    short scroll_x;
    short scroll_y;
    unsigned char events;
    #ifdef __cplusplus
    unsigned char get(MouseEvent event);
    void reset(unsigned char except_e);
    #endif
}SjenaMouse;

/* Sjena/Input/Mouse:
    - Checks if "event" is set.
    - Multiple events inside the paramenter event act like OR.
    - Returns false(0) if pointer is missing.
*/
unsigned char sjena_mouse_get(SjenaMouse* mouse, MouseEvent event);

// Sjena/Input/Mouse: Resets everything except "except_e" flags.
void sjena_mouse_reset(SjenaMouse* mouse, unsigned char except_e);





typedef enum SjenaInputHeaderFlag : unsigned char{
    SJENA_INPUT_DEVICE_MOUSE            = 1<<0,
    SJENA_INPUT_DEVICE_KEYBOARD         = 1<<1,
    SJENA_INPUT_SETTING_MOUSE_BG        = 1<<2,
    SJENA_INPUT_SETTING_KEYBOARD_BG     = 1<<3,
    SJENA_INPUT_STATE_FOCUSED           = 1<<4,
    SJENA_INPUT_STATE_KEYBOARD_IN_FG    = 1<<5,
    SJENA_INPUT_EVENT_MOUSE             = 1<<6,
    SJENA_INPUT_EVENT_KEYBOARD          = 1<<7
}SjenaInputHeaderFlag;

typedef unsigned char SjenaInputHeaderMask;

#define SJENA_INPUT_DEVICE_ALL (SJENA_INPUT_DEVICE_KEYBOARD | SJENA_INPUT_DEVICE_MOUSE)
#define SJENA_INPUT_CONFIG_BG_MOUSE (SJENA_INPUT_DEVICE_MOUSE | SJENA_INPUT_SETTING_MOUSE_BG)
#define SJENA_INPUT_CONFIG_BG_KEYBOARD (SJENA_INPUT_DEVICE_KEYBOARD | SJENA_INPUT_SETTING_KEYBOARD_BG)
#define SJENA_INPUT_CONFIG_BG_ALL (SJENA_INPUT_CONFIG_BG_MOUSE | SJENA_INPUT_CONFIG_BG_KEYBOARD)

typedef struct Input{
    SjenaMouse mouse;
    SjenaKeyboard keyboard;

    // TODO: give method to easily check events & states
    SjenaInputHeaderMask header;

    #ifdef __cplusplus
    unsigned char setup(Window* window, SjenaInputHeaderMask settings);
    unsigned char destroy();
    unsigned char callback(WINDOW_MSG_CODE msg, unsigned long long code, unsigned long long data);
    void handler();
    void reset();
    void full_reset();
    #endif
}Input;

unsigned char input_callback(void* class_ptr, WINDOW_MSG_CODE msg, unsigned long long code, unsigned long long data);
void input_handler(Input* input);
void input_reset(Input* input);
void input_full_reset(Input* input);

#ifdef __cplusplus
}
#endif