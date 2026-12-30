#include "Interface.h"

int main() {
    Controller cc(true);
    Interface ii(true, &cc);
    ifstream s("run.txt");
    return ii.run(s) == 0 ? 0 : 1;
}
