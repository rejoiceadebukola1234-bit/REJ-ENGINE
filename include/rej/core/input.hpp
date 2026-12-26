
#pragma once

#include <unordered_map>
#include <cstdint>

namespace rej {

enum class KeyCode : std::uint16_t {
    Unknown = 0,

    A, B, C, D, E, F, G,
    H, I, J, K, L, M, N,
    O, P, Q, R, S, T, U,
    V, W, X, Y, Z,

    Space,
    Enter,
    Escape,
    Tab,
    Backspace,

    Left,
    Right,
    Up,
    Down,

    Shift,
    Control,
    Alt
};

enum class MouseButton : std::uint8_t {
    Left = 0,
    Right,
    Middle
};

class Input {
public:
    Input() = default;

    void update();

    void set_key_state(KeyCode key, bool pressed);

    void set_mouse_button_state(
        MouseButton button,
        bool pressed
    );

    void set_mouse_position(int x, int y);

    bool is_key_pressed(KeyCode key) const;

    bool is_key_down(KeyCode key) const;

    bool is_key_released(KeyCode key) const;

    bool is_mouse_button_pressed(
        MouseButton button
    ) const;

    int mouse_x() const;

    int mouse_y() const;

private:
    std::unordered_map<KeyCode, bool> current_keys_;
    std::unordered_map<KeyCode, bool> previous_keys_;

    std::unordered_map<MouseButton, bool> current_mouse_buttons_;

    int mouse_x_ = 0;
    int mouse_y_ = 0;
};

}
