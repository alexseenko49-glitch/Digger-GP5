#include "game/ui/story_ui.h"
#include <functional>
#include "game/ui/widgets.h"
#include "core/assets.h"
#include "core/input.h"
#include <algorithm>

namespace game::ui {

void StoryUI::open(std::vector<StorySlide> slides, std::function<void()> done) {
    slides_ = std::move(slides);
    i_ = 0;
    t_ = 0;
    done_ = std::move(done);
    open_ = !slides_.empty();
}

void StoryUI::next() {
    if (!open_) return;
    if (i_ + 1 < slides_.size()) { i_++; t_ = 0; return; }
    open_ = false;
    auto f = done_;
    done_ = nullptr;
    if (f) f();
}

void StoryUI::draw() {
    if (!open_) return;
    t_ += GetFrameTime();
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    const StorySlide& sl = slides_[i_];
    DrawRectangleGradientV(0, 0, (int)W, (int)H, Color{0, 0, 0, 235}, Color{20, 12, 4, 245});
    float cw = std::min(W * 0.86f, 760 * s);
    Rectangle card = {(W - cw) / 2, H * 0.1f, cw, H * 0.8f};
    if (sl.note) {
        DrawRectangleRounded(card, 0.02f, 4, Color{236, 222, 186, 255});
        DrawRectangleRoundedLinesEx(card, 0.02f, 4, 2 * s, Color{150, 120, 70, 255});
    }
    Color tc = sl.note ? Color{50, 36, 20, 255} : T.text;
    core::drawText(sl.caption, {card.x + 30 * s, card.y + 24 * s}, 24 * s, sl.note ? Color{140, 70, 20, 255} : T.accent, true);
    float y = card.y + 70 * s;
    float fs = 24 * s;
    for (size_t k = 0; k < sl.paras.size(); k++) {
        float appear = std::clamp((t_ - k * 0.5f) / 0.5f, 0.0f, 1.0f);
        Color c = tc;
        c.a = (unsigned char)(255 * appear);
        y += core::drawTextWrapped(sl.paras[k], {card.x + 30 * s, y}, fs, card.width - 60 * s, c) + 14 * s;
    }
    if (!sl.signature.empty()) {
        core::drawText(sl.signature, {card.x + card.width - 30 * s - core::measureText(sl.signature, fs).x, y}, fs, tc);
        y += 40 * s;
    }
    float x = card.x + 30 * s;
    for (auto& r : sl.rewards) {
        Vector2 m = core::measureText(r, 22 * s, true);
        DrawRectangleRounded({x, y, m.x + 28 * s, 40 * s}, 0.4f, 6, Color{70, 56, 24, 255});
        core::drawText(r, {x + 14 * s, y + 9 * s}, 22 * s, T.accent, true);
        x += m.x + 40 * s;
    }
    if (!sl.rewards.empty()) y += 56 * s;
    if (!sl.ending.empty()) core::drawText(sl.ending, {card.x + 30 * s, y}, 22 * s, T.dim);
    std::string bt = sl.button.empty() ? (i_ + 1 < slides_.size() ? "Далее" : "Закрыть") : sl.button;
    Rectangle br = {card.x + card.width - 250 * s, card.y + card.height - 70 * s, 220 * s, 52 * s};
    if (button(br, bt, true) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_E)) next();
}

}  // namespace game::ui
