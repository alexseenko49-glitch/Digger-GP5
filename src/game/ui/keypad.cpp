#include "game/ui/keypad.h"
#include <functional>
#include <algorithm>
#include "game/ui/widgets.h"
#include "core/assets.h"
#include "core/sfx.h"
#include <cmath>

namespace game::ui {

void KeypadUI::open(const std::string& title, std::function<bool(const std::string&)> onSubmit) {
    title_ = title;
    code_.clear();
    errT_ = 0;
    onSubmit_ = std::move(onSubmit);
    open_ = true;
}

void KeypadUI::close() {
    if (!open_) return;
    open_ = false;
    if (onClose) onClose();
}

void KeypadUI::submit(const std::string& code) {
    code_ = code;
    bool ok = onSubmit_ ? onSubmit_(code) : true;
    if (ok) { close(); return; }
    errT_ = 1.2f;
    code_.clear();
}

void KeypadUI::draw() {
    if (!open_) return;
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    if (errT_ > 0) errT_ -= GetFrameTime();
    dimBackground(190);
    float pw = 440 * s, ph = std::min(H * 0.94f, 540 * s);
    Rectangle fr = {(W - pw) / 2, (H - ph) / 2, pw, ph};
    frame(fr, title_);
    if (button({fr.x + fr.width - 120 * s, fr.y + 10 * s, 106 * s, 40 * s}, "Закрыть") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK)) {
        close();
        return;
    }
    // display
    Rectangle disp = {fr.x + 24 * s, fr.y + 66 * s, fr.width - 48 * s, 70 * s};
    float shake = errT_ > 0 ? std::sin(errT_ * 50) * 8 * s * errT_ : 0;
    disp.x += shake;
    DrawRectangleRounded(disp, 0.15f, 6, Color{12, 20, 12, 255});
    DrawRectangleRoundedLinesEx(disp, 0.15f, 6, 2 * s, errT_ > 0 ? T.bad : Color{90, 140, 90, 255});
    std::string shown;
    for (int i = 0; i < 4; i++) shown += i < (int)code_.size() ? std::string(1, code_[i]) + " " : "_ ";
    core::drawTextCentered(errT_ > 0 ? "ОШИБКА" : shown, disp, 40 * s, errT_ > 0 ? T.bad : Color{120, 255, 120, 255}, true, errT_ > 0);
    float y = disp.y + disp.height + 8 * s;
    if (!hint.empty()) core::drawTextCentered(hint, {fr.x, y, fr.width, 24 * s}, 17 * s, T.dim);
    // keys
    const char* keys[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "C", "0", "OK"};
    float gap = 10 * s, top = y + 34 * s;
    float kw = (fr.width - 48 * s - 2 * gap) / 3, kh = std::min(70 * s, (fr.y + fr.height - 20 * s - top - 3 * gap) / 4);
    for (int i = 0; i < 12; i++) {
        Rectangle r = {fr.x + 24 * s + (i % 3) * (kw + gap), top + (i / 3) * (kh + gap), kw, kh};
        std::string k = keys[i];
        bool pressed = button(r, k, k == "OK", true, 30 * s);
        if (!pressed) {
            if (k == "OK") pressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
            else if (k == "C") pressed = IsKeyPressed(KEY_BACKSPACE);
            else pressed = IsKeyPressed((KeyboardKey)(KEY_ZERO + (k[0] - '0'))) || IsKeyPressed((KeyboardKey)(KEY_KP_0 + (k[0] - '0')));
        }
        if (!pressed) continue;
        core::sfx::play(core::sfx::Id::Click, 0.6f, k == "OK" ? 0.8f : 1.2f);
        if (k == "C") { if (!code_.empty()) code_.pop_back(); }
        else if (k == "OK") { if (code_.size() == 4) { submit(code_); return; } }
        else if (code_.size() < 4) code_ += k;
    }
}

}  // namespace game::ui
