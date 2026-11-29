// game/inventory.h — backpack contents (name + condition per item) and the backpack itself.
#pragma once
#include <string>
#include <vector>

namespace game {

struct InvItem {
    std::string name;
    int cond = 0;   // 0 = intact .. 3 = broken
};

struct Bag {
    int level = 0;  // index into items::bags()
    int cond = 0;
};

class Inventory {
public:
    std::vector<InvItem> items;
    Bag bag;
    int extra = 0;                                 // extra slots from workbench upgrades

    bool has(const std::string& n) const { return indexOf(n) >= 0; }
    int indexOf(const std::string& n) const;
    int count(const std::string& n) const;
    int cond(const std::string& n) const;          // condition of the first such item (0 if none)
    void add(const std::string& n, int cond = 0);
    bool remove(const std::string& n);             // removes the first occurrence
    void removeAt(int i);
    int used() const;                              // furniture does not take backpack space
    int capacity() const;
    bool isFull() const { return used() >= capacity(); }
    int maskCount() const;
    void clear() { items.clear(); }
};

}  // namespace game
