#include <iostream>
#include <cassert>
#include "equipment.hpp"
using namespace std;


int main() {
    Camera c("C001", "Canon R6", 5);
    assert(c.available() == 5);
    assert(c.borrow(2) && c.available() == 3);
    assert(!c.borrow(4)&&c.available()==3);
    assert(!c.borrow(0)&&!c.borrow(-1));
    assert(!c.giveBack(99)&& c.borrowed()==2);

    bool threw = false;
    try {Camera bad{"", "x", 1}; } catch (const invalid_argument&) {threw = true; }
    assert(threw);
    cout << "Build ok" << endl;
    return 0;
}