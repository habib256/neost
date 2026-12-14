// Entrée autonome du banc Windows, sans dépendance au bureau ni aux ROM.
#include <cstdio>

int testNfHostFs();

int main() {
    const int status = testNfHostFs();
    std::puts(status ? "[HostFS] FAIL" : "[HostFS] PASS");
    return status;
}
