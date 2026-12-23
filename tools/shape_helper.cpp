// helper for build_arabic_text.py: reads UTF-8 lines, prints the shaped cell codes of each line as hex
#include "ArabicShaper.h"
#include <cstdio>
#include <iostream>
int main() {
    std::string l;
    while (std::getline(std::cin, l)) {
        std::string s = ArabicShaper::shape(l);
        for (size_t i = 0; i < s.size(); i++) printf("%02x", (unsigned char)s[i]);
        printf("\n");
    }
    return 0;
}
