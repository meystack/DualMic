// SPDX-License-Identifier: GPL-3.0-only
#include "../drivers/macos/Route.h"
#include <iostream>
#define CHECK(x) do { if (!(x)) { std::cerr << "failed: " #x "\n"; return 1; } } while(false)
int main() {
    using namespace dual::macroute;
    CHECK(choose("",false,true,true)==Choice::integrated);
    CHECK(choose("",false,true,false)==Choice::integrated);
    CHECK(choose("",false,false,true)==Choice::blackHole);
    CHECK(choose("",false,false,false)==Choice::missing);
    CHECK(choose(legacy,false,true,true)==Choice::integrated);
    CHECK(choose(legacy,true,true,true)==Choice::blackHole);
    CHECK(choose(legacy,true,true,false)==Choice::missing);
    CHECK(choose(mic,true,false,true)==Choice::missing);
    CHECK(choose(mic,true,true,false)==Choice::integrated);
    CHECK(choose("Studio headphones",false,true,true)==Choice::saved);
}
