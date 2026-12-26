
#include "rej/core/input.hpp"

namespace rej {

void Input::update()
{
    previous_keys_ = current_keys_;
}

void Input::set_key_state(KeyCode key, bool pressed)
{
    current_keys_[key] = pressed;
}

void Input::set_mouse_button_state(
    MouseButton button,
    bool pressed
)
{
    current_mouse_buttons_[button] = pressed;
}

void Input::set_mouse_position(int x, int y)
{
    mouse_x_ = x;
    mouse_y_ = y;
}

bool Input::is_key_pressed(KeyCode key) const
{
    auto it = current_keys_.find(key);

    return it != current_keys_.end() && it->second;
}

bool Input::is_key_down(KeyCode key) const
{
    auto current = current_keys_.find(key);
    auto previous = previous_keys_.find(key);

    const bool is_current =
        current != current_keys_.end() && current->second;

    const bool was_previous =
        previous != previous_keys_.end() && previous->second;

    return is_current && !was_previous;
}

bool Input::is_key_released(KeyCode key) const
{
    auto current = current_keys_.find(key);
    auto previous = previous_keys_.find(key);

    const bool is_current =
        current != current_keys_.end() && current->second;

    const bool was_previous =
        previous != previous_keys_.end() && previous->second;

    return !is_current && was_previous;
}

bool Input::is_mouse_button_pressed(
    MouseButton button
) const
{
    auto it = current_mouse_buttons_.find(button);

    return it != current_mouse_buttons_.end() && it->second;
}

int Input::mouse_x() const
{
    return mouse_x_;
}

int Input::mouse_y() const
{
    return mouse_y_;
}

}
