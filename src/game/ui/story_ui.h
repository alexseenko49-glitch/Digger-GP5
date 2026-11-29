// game/ui/story_ui.h — story overlay (prologue slides, grandfather notes, epilogue).
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace game::ui {

struct StorySlide {
    std::string caption;               // "Пролог", "Записка деда · 1/3"
    std::vector<std::string> paras;
    std::string signature;             // "— Дед Тимофей"
    std::vector<std::string> rewards;  // reward chips
    std::string ending;                // "Продолжение следует…"
    std::string button;                // defaults: "Далее" / "Закрыть"
    bool note = false;                 // paper-note style
};

class StoryUI {
public:
    void open(std::vector<StorySlide> slides, std::function<void()> done);
    bool isOpen() const { return open_; }
    void next();                       // advance (also used by autotest)
    void draw();
private:
    bool open_ = false;
    std::vector<StorySlide> slides_;
    size_t i_ = 0;
    float t_ = 0;
    std::function<void()> done_;
};

}  // namespace game::ui
