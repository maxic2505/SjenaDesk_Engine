#include "SjenaDeskEngine/Input/Input.h"

unsigned char SjenaKeyboard::get_key         (const SjenaKeyCode code){return (held_keys & code) ? 1 : 0;}


unsigned char SjenaKeyboard::get_key_down    (const SjenaKeyCode code){return (pressed_keys & code) ? 1 : 0;}

void SjenaKeyboard::set_key(const SjenaKeyCode code, const unsigned char state){
    held_keys = (held_keys & ~code) | (state ? code : 0);
}

void SjenaKeyboard::set_key_down(const SjenaKeyCode code){
    pressed_keys |= code;
}

void SjenaKeyboard::callback(SjenaKeyCode code, int value){
    if(code == SJENA_KEY_NULL)return;
    unsigned char down = value > 0;
    unsigned char was_down = this->get_key(code);

    this->set_key(code, down);

    if (down && !was_down)this->set_key_down(code);
}


unsigned char sjena_keyboard_get_key(SjenaKeyboard* keyboard, const SjenaKeyCode code){
    return (keyboard) ? keyboard->get_key(code) : 0;
}


unsigned char sjena_keyboard_get_key_down(SjenaKeyboard* keyboard, const SjenaKeyCode code){
    return (keyboard) ? keyboard->get_key_down(code) : 0;
}


void sjena_keyboard_set_key(SjenaKeyboard* keyboard, const SjenaKeyCode code, const unsigned char state){
    if(keyboard) keyboard->set_key(code, state);
}


void sjena_keyboard_set_key_down(SjenaKeyboard* keyboard, const SjenaKeyCode code){
    if (keyboard) keyboard->set_key_down(code);
}


void sjena_keyboard_callback(SjenaKeyboard* keyboard, SjenaKeyCode code, int value){
    if (keyboard) keyboard->callback(code, value);
}




unsigned char SjenaMouse::get(MouseEvent event){
    return (this->events & event) ? 1 : 0;
}

void SjenaMouse::reset(unsigned char except_e){
    // Mouse
    this->acceleration = iVec2{0, 0};
    this->scroll_x = 0;
    this->scroll_y = 0;
    this->events &= except_e;
}

unsigned char sjena_mouse_get(SjenaMouse* mouse, MouseEvent event){
    return (mouse) ? mouse->get(event) : 0;
}

void sjena_mouse_reset(SjenaMouse* mouse, unsigned char except_e){
    if(mouse) mouse->reset(except_e);
}





// Input.reset() / will reset your getkeydown keys. Place it idealy between your Input Requests and callback/handler frame
void Input::reset(){
    // Keyboard
    this->keyboard.pressed_keys = 0ULL;

    // Remove every Mpuse Input Except Mouse held Keys
    this->mouse.acceleration = iVec2{0, 0};
    this->mouse.scroll_x = 0;
    this->mouse.scroll_y = 0;
    this->mouse.events &= SJENA_MOUSE_STATE_ALL;

    // Input
    this->header &= (SJENA_INPUT_CONFIG_BG_ALL);
}
void Input::full_reset(){
    // Keyboard
    this->keyboard.pressed_keys = 0ULL;
    this->keyboard.held_keys = 0ULL;

    // Mouse
    this->mouse.acceleration = iVec2{0, 0};
    this->mouse.scroll_x = 0;
    this->mouse.scroll_y = 0;
    this->mouse.events = 0;

    // Header
    this->header &= (SJENA_INPUT_CONFIG_BG_ALL);
}
unsigned char input_callback(void* class_ptr, WINDOW_MSG_CODE msg, unsigned long long code, unsigned long long data){
    return ((Input*)class_ptr)->callback(msg, code, data);
}
void input_handler(Input* input){
    if (input) input->handler();
}
void input_reset(Input* input){
    if (input) input->reset();
}
void input_full_reset(Input* input){
    if (input) input->full_reset();
}