#include "ArabicShaper.h"
#include "ArabicGlyphs.h"

#include <vector>

namespace {

struct Elem {
    bool tag;
    std::string raw;   // tag text, or empty
    unsigned int cp;   // code point when !tag
};

const ArabicLetter* findLetter(unsigned int cp) {
    if (cp < 0x060C || cp > 0x064A) return 0;
    for (int i = 0; i < ARABIC_LETTER_COUNT; i++) {
        if (ARABIC_LETTERS[i].cp == cp) return &ARABIC_LETTERS[i];
    }
    return 0;
}

// decode UTF-8, keep [...] tags as opaque elements, drop diacritics and tatweel
void decode(const std::string& s, std::vector<Elem>& out) {
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        if (c == '[') {
            size_t j = s.find(']', i);
            if (j == std::string::npos) j = s.size() - 1;
            Elem e; e.tag = true; e.raw = s.substr(i, j - i + 1); e.cp = 0;
            out.push_back(e);
            i = j + 1;
            continue;
        }
        unsigned int cp = c;
        int len = 1;
        if (c >= 0xF0 && i + 3 < s.size() + 0) { cp = ((c & 0x07) << 18) | (((unsigned char)s[i+1] & 0x3F) << 12) | (((unsigned char)s[i+2] & 0x3F) << 6) | ((unsigned char)s[i+3] & 0x3F); len = 4; }
        else if (c >= 0xE0 && i + 2 < s.size() + 0) { cp = ((c & 0x0F) << 12) | (((unsigned char)s[i+1] & 0x3F) << 6) | ((unsigned char)s[i+2] & 0x3F); len = 3; }
        else if (c >= 0xC0 && i + 1 < s.size() + 0) { cp = ((c & 0x1F) << 6) | ((unsigned char)s[i+1] & 0x3F); len = 2; }
        i += len;
        if ((cp >= 0x064B && cp <= 0x0652) || cp == 0x0640 || cp == 0x200F || cp == 0x200E || cp == 0x061C) continue;
        Elem e; e.tag = false; e.cp = cp;
        out.push_back(e);
    }
}

// Latin-1 range characters (French accents) keep their byte; everything else unknown becomes '?'
unsigned char plainByte(unsigned int cp) {
    if (cp >= 0x0660 && cp <= 0x0669) return (unsigned char)('0' + (cp - 0x0660));   // Arabic-Indic digits
    if (cp == 0x00A0) return ' ';
    if (cp < 0x100) return (unsigned char)cp;
    return '?';
}

void appendForm(std::string& out, const unsigned char* cells) {
    for (int k = 0; k < 4 && cells[k]; k++) out += (char)cells[k];
}

}

std::string ArabicShaper::shape(const std::string& utf8) {
    std::vector<Elem> el;
    decode(utf8, el);

    std::string out;
    int n = (int)el.size();
    for (int i = 0; i < n; i++) {
        if (el[i].tag) { out += el[i].raw; continue; }
        const ArabicLetter* L = findLetter(el[i].cp);
        if (L == 0) { out += (char)plainByte(el[i].cp); continue; }
        if (L->join == 0) { appendForm(out, L->form[0]); continue; }

        bool prevJoins = false;                      // previous letter reaches towards this one
        for (int k = i - 1; k >= 0; k--) {
            if (el[k].tag) continue;
            const ArabicLetter* P = findLetter(el[k].cp);
            prevJoins = (P != 0 && P->join == 2);
            break;
        }
        bool nextJoins = false;                      // next letter accepts a connection from this one
        if (L->join == 2) {
            for (int k = i + 1; k < n; k++) {
                if (el[k].tag) continue;
                const ArabicLetter* N = findLetter(el[k].cp);
                nextJoins = (N != 0 && N->join >= 1);
                break;
            }
        }
        int f = 0;                                   // 0 isolated, 1 final, 2 initial, 3 medial
        if (prevJoins && nextJoins && L->form[3][0]) f = 3;
        else if (prevJoins && L->form[1][0]) f = 1;
        else if (nextJoins && L->form[2][0]) f = 2;
        appendForm(out, L->form[f]);
    }
    return out;
}
