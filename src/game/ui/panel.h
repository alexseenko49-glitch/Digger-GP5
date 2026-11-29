// game/ui/panel.h — generic item-grid panel (backpack, shops, sell, fridge, workbench, catalog).
// Port of the original panel(title, getItems, onPick): entries are regenerated every frame.
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace game::ui {

struct PanelEntry {
    std::string item;     // item name (icon + title), translated on draw
    std::string title;    // optional title override (defaults to item)
    std::string sub;      // subtitle (price, condition...)
    bool highlight = false;
    bool disabled = false;
    int rarity = -1;      // artifacts: coloured frame + rarity label (items::Rarity)
    std::function<void()> pick;
};

struct PanelDef {
    std::string title;
    std::function<std::vector<PanelEntry>()> entries;
    std::string footer;   // optional hint line
};

class PanelUI {
public:
    void open(PanelDef def);
    void close();
    bool isOpen() const { return open_; }
    // draws and handles input; returns false once closed
    bool draw();
    // for autotest: pick entry i programmatically
    bool pickIndex(int i);
    int entryCount() const { return (int)cache_.size(); }
    const std::vector<PanelEntry>& entries() const { return cache_; }
    std::function<void()> onClose;

private:
    bool open_ = false;
    PanelDef def_;
    float scroll_ = 0;
    std::vector<PanelEntry> cache_;
};

}  // namespace game::ui
