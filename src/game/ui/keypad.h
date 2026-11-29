// game/ui/keypad.h — 4-digit code lock overlay (hermetic door of «Объект-17»), touch friendly.
#pragma once
#include <functional>
#include <string>

namespace game::ui {

class KeypadUI {
public:
    void open(const std::string& title, std::function<bool(const std::string&)> onSubmit);   // return true to close
    void close();
    bool isOpen() const { return open_; }
    void draw();
    void submit(const std::string& code);   // also used by the autotest
    std::function<void()> onClose;
    std::string hint;                       // shown under the display (known digits)

private:
    bool open_ = false;
    std::string title_, code_;
    float errT_ = 0;
    std::function<bool(const std::string&)> onSubmit_;
};

}  // namespace game::ui
