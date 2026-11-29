#include "game/inventory.h"
#include "game/items.h"

namespace game {

int Inventory::indexOf(const std::string& n) const {
    for (size_t i = 0; i < items.size(); i++) if (items[i].name == n) return (int)i;
    return -1;
}
int Inventory::count(const std::string& n) const {
    int c = 0;
    for (auto& it : items) if (it.name == n) c++;
    return c;
}
int Inventory::cond(const std::string& n) const {
    int i = indexOf(n);
    return i < 0 ? 0 : items[i].cond;
}
void Inventory::add(const std::string& n, int c) { items.push_back({n, c}); }
bool Inventory::remove(const std::string& n) {
    int i = indexOf(n);
    if (i < 0) return false;
    items.erase(items.begin() + i);
    return true;
}
void Inventory::removeAt(int i) {
    if (i >= 0 && i < (int)items.size()) items.erase(items.begin() + i);
}
int Inventory::used() const {
    int u = 0;
    for (auto& it : items) if (!items::isFurniture(it.name)) u++;
    return u;
}
int Inventory::capacity() const { return items::bagCapacity(bag.level, bag.cond) + extra; }
int Inventory::maskCount() const {
    int c = 0;
    for (auto& it : items) if (items::isMask(it.name)) c++;
    return c;
}

}  // namespace game
