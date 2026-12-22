#include "limb_buffer.hpp"
#include <cassert>
#include <iostream>
#include <utility>

int main() {
    LimbBuffer a(4);
    a.resize(2);
    a.data()[0] = 7;
    a.data()[1] = 9;

    LimbBuffer b(a);
    LimbBuffer c(std::move(a));
    assert(a.length() == 0);

    b = c;
    LimbBuffer d(1);
    d = std::move(b);
    assert(d.length() == 2 && d.data()[0] == 7 && d.data()[1] == 9);

    // Self-assignment safety (indirect reference avoids -Wself-assign-overloaded)
    LimbBuffer& d_ref = d;
    d = d_ref;
    assert(d.length() == 2 && d.data()[0] == 7 && d.data()[1] == 9);

    // Zero capacity, shrink then regrow must zero new tail
    LimbBuffer z(0);
    assert(z.length() == 0 && z.capacity() == 0);
    z.resize(3);
    z.data()[0] = 11;
    z.data()[1] = 22;
    z.data()[2] = 33;
    z.resize(1);
    z.resize(3);
    assert(z.data()[0] == 11 && z.data()[1] == 0 && z.data()[2] == 0);

    // Copy and resize of a moved-from buffer
    LimbBuffer moved_copy(a);
    assert(moved_copy.length() == 0);
    a.resize(2);
    assert(a.length() == 2 && a.data()[0] == 0 && a.data()[1] == 0);

    std::cout << "LimbBuffer OK\n";
    return 0;
}
