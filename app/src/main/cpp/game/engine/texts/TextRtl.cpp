/*
    Zelda Navi's Quest - Android port (The Soim)
    Right-to-left drawing of Arabic text. Same cell grid, same word wrapping and same box
    as the original left-to-right code: only the horizontal position of every cell is mirrored,
    so no menu / dialogue layout of the game changes.
*/
#include "Text.h"
#include "TextManager.h"
#include "ArabicShaper.h"

#include <vector>

namespace {

struct Cell {
    unsigned char ch;
    int style;
    int logical;   // index in reading order (used by the typewriter effect)
    int line;
    int col;
};

bool isAlnum(unsigned char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool isJoinPunct(unsigned char c) {
    return c == '.' || c == ',' || c == ':' || c == '/' || c == '-' || c == '%' || c == '\'';
}

unsigned char mirrorChar(unsigned char c) {
    if (c == '(') return ')';
    if (c == ')') return '(';
    return c;
}

// marks the cells that belong to a left-to-right run (digits, latin words, numbers like 1.5)
void markLtr(const std::vector<Cell>& v, size_t a, size_t b, std::vector<char>& ltr) {
    for (size_t i = a; i < b; i++) ltr[i] = isAlnum(v[i].ch) ? 1 : 0;
    for (size_t i = a + 1; i + 1 < b; i++) {
        if (isJoinPunct(v[i].ch) && ltr[i - 1] && isAlnum(v[i + 1].ch)) ltr[i] = 1;
    }
    for (size_t i = a + 1; i < b; i++) {
        if (v[i].ch == '%' && ltr[i - 1]) ltr[i] = 1;      // 100%
    }
}

}

// parse "text [c=2]more" into cells (style tags are zero width, like the original code)
static void parseCells(const string& s, std::vector<Cell>& cells) {
    int style = 0;
    bool in = false;
    unsigned int begin = 0;
    int logical = 0;
    for (unsigned int i = 0; i < s.length(); i++) {
        if (in) {
            if (s[i] == ']') {
                string value = s.substr(begin + 3, i - begin - 1);
                int number = 0;
                istringstream ss(value);
                ss >> number;
                style = number;
                in = false;
            }
        } else if (s[i] == '[') {
            begin = i;
            in = true;
        } else {
            Cell c;
            c.ch = mirrorChar((unsigned char)s[i]);
            c.style = style; c.logical = logical++; c.line = 0; c.col = 0;
            cells.push_back(c);
        }
    }
}

void Text::displayLineRtl(int x, int y, int l, Surface* surface) {
    int space = TextManager::getInstance()->getWSpace();
    if (l == -1) l = length;

    std::vector<Cell> cells;
    parseCells(text, cells);
    size_t n = cells.size();
    if (n == 0) return;

    // visual order: everything reversed, then the left-to-right runs put back
    std::vector<char> ltr(n, 0);
    markLtr(cells, 0, n, ltr);
    std::vector<Cell> vis(cells.rbegin(), cells.rend());
    std::vector<char> vltr(ltr.rbegin(), ltr.rend());
    size_t i = 0;
    while (i < n) {
        if (!vltr[i]) { i++; continue; }
        size_t j = i;
        while (j < n && vltr[j]) j++;
        for (size_t a = i, b = j - 1; a < b; a++, b--) { Cell t = vis[a]; vis[a] = vis[b]; vis[b] = t; }
        i = j;
    }

    for (size_t k = 0; k < n; k++) {
        if (vis[k].logical >= l) continue;
        if (surface == 0) {
            TextManager::getInstance()->drawLetter(vis[k].ch, x + (int)k * space, y, vis[k].style);
        } else {
            TextManager::getInstance()->drawLetterOnSurface(vis[k].ch, x + (int)k * space, y, surface, vis[k].style);
        }
    }
}

void Text::displayBoxRtl(int x, int y, int l) {
    if (l == -1) l = lengthInBox;

    int wSpace = TextManager::getInstance()->getWSpace();
    int hSize = TextManager::getInstance()->getHSize();
    int nbRows = wBox / wSpace;

    // 1) same line breaking as Text::displayBox
    std::vector<Cell> placed;
    int style = 0, count = 0, countRow = 0, countLine = 0;
    unsigned int begin = 0;
    bool in = false, newWord = true;
    for (unsigned int i = 0; i < inBox.length() && count < l; i++) {
        if (in) {
            if (inBox[i] == ']') {
                string value = inBox.substr(begin + 3, i - begin - 1);
                int number = 0;
                istringstream ss(value);
                ss >> number;
                style = number;
                in = false;
            }
            continue;
        }
        if (inBox[i] == '[') { begin = i; in = true; continue; }

        if (inBox[i] == ' ') {
            if (countRow + 1 > nbRows) { countRow = 0; countLine++; }
            newWord = true;
        } else if (newWord) {
            int tmp = wordSize(inBox, i);
            if (tmp == 0) tmp = 1;
            if (countRow + tmp > nbRows) { countRow = 0; countLine++; }
            newWord = false;
        }

        if (countRow == 0 && inBox[i] == ' ' && i + 1 < inBox.length() && inBox[i + 1] != ' ') {
            countRow--;
        } else {
            Cell c;
            c.ch = mirrorChar((unsigned char)inBox[i]);
            c.style = style; c.logical = count; c.line = countLine; c.col = countRow;
            placed.push_back(c);
        }
        count++;
        countRow++;
    }

    // 2) per line: put left-to-right runs back, then mirror the columns inside the box
    size_t n = placed.size();
    std::vector<char> ltr(n, 0);
    size_t a = 0;
    while (a < n) {
        size_t b = a;
        while (b < n && placed[b].line == placed[a].line) b++;
        markLtr(placed, a, b, ltr);
        size_t i = a;
        while (i < b) {
            if (!ltr[i]) { i++; continue; }
            size_t j = i;
            while (j < b && ltr[j]) j++;
            int lo = placed[i].col, hi = placed[j - 1].col;
            for (size_t k = i; k < j; k++) placed[k].col = lo + hi - placed[k].col;
            i = j;
        }
        a = b;
    }
    for (size_t k = 0; k < n; k++) {
        int px = x + (nbRows - 1 - placed[k].col) * wSpace;
        TextManager::getInstance()->drawLetter(placed[k].ch, px, y + placed[k].line * hSize, placed[k].style);
    }
}
