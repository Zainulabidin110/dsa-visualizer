#include <SFML/Graphics.hpp>
#include <windows.h>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <random>
#include <cmath>
#include <cstdint>

enum Screen { SPLASH, MENU, RACE, STEP_MODE, RESULTS, RADIX };
enum AlgoType { BUBBLE, SELECTION, INSERTION, QUICK };
enum ArrMode { RANDOM_ARR, SORTED_ARR, REVERSE_ARR };

sf::RectangleShape mkBtn(float x, float y, float w, float h, sf::Color c) {
    sf::RectangleShape b(sf::Vector2f(w, h));
    b.setPosition({ x,y });
    b.setFillColor(c);
    b.setOutlineColor(sf::Color(255, 255, 255, 25));
    b.setOutlineThickness(1.f);
    return b;
}

sf::Text mkTxt(sf::Font& f, const std::string& s, unsigned sz, sf::Color c, float x, float y) {
    sf::Text t(f, s, sz);
    t.setFillColor(c);
    t.setPosition({ x,y });
    return t;
}

bool clicked(sf::RectangleShape& b, sf::Vector2f mp) {
    return b.getGlobalBounds().contains(mp);
}

void centerText(sf::Text& t, sf::RectangleShape& b) {
    float x = b.getPosition().x, y = b.getPosition().y;
    float w = b.getSize().x, h = b.getSize().y;
    float tw = t.getLocalBounds().size.x;
    float th = t.getLocalBounds().size.y;
    t.setPosition({ x + (w - tw) / 2.f,y + (h - th) / 2.f - 4.f });
}

// ---- Simple sound feedback (Windows Beep API, no sfml-audio needed) ----
void beepCompare() { Beep(500, 25); }
void beepSwap()    { Beep(850, 40); }
void beepDone()    { Beep(1200, 120); }
void beepStart()   { Beep(660, 90); }
void beepClick()   { Beep(700, 30); }

struct Lane {
    std::vector<int> arr;
    AlgoType type;
    std::string name, complexity;
    sf::Color color;
    bool done = false;
    int i = 0, j = 0, minIdx = 0;
    std::vector<std::pair<int, int>> stk;
    int lo = 0, hi = 0, qi = -1, qj = 0, pivot = 0;
    bool partitioning = false;
    int comparisons = 0, swaps = 0;
    int h1 = -1, h2 = -1;
    std::string action = "";
    float progress = 0.f;
    int totalExp = 0;
};

std::vector<int> baseArr;

std::vector<int> genArr(int n, ArrMode mode) {
    std::vector<int> a;
    if (mode == RANDOM_ARR) {
        std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int> dist(20, 260);
        for (int i = 0;i < n;i++) a.push_back(dist(rng));
    }
    else if (mode == SORTED_ARR) {
        for (int i = 0;i < n;i++) a.push_back(20 + i * (240 / n));
    }
    else {
        for (int i = 0;i < n;i++) a.push_back(260 - i * (240 / n));
    }
    return a;
}

void resetLane(Lane& l, std::vector<int> arr) {
    l.arr = arr; l.done = false;
    l.i = 0; l.j = 0; l.minIdx = 0;
    l.stk.clear(); l.partitioning = false;
    l.comparisons = 0; l.swaps = 0;
    l.h1 = -1; l.h2 = -1;
    l.action = ""; l.progress = 0.f;
    int n = (int)arr.size();
    l.totalExp = n * (n - 1) / 2;
    if (l.type == QUICK) l.stk.push_back({ 0,n - 1 });
}

void stepBubble(Lane& l, bool sound) {
    int n = (int)l.arr.size();
    if (l.i >= n - 1) { if (!l.done && sound) beepDone(); l.done = true;l.progress = 1.f;return; }
    if (l.j < n - l.i - 1) {
        l.h1 = l.j;l.h2 = l.j + 1;l.comparisons++;
        if (l.arr[l.j] > l.arr[l.j + 1]) {
            l.action = "Swap: " + std::to_string(l.arr[l.j]) + " > " + std::to_string(l.arr[l.j + 1]);
            std::swap(l.arr[l.j], l.arr[l.j + 1]);l.swaps++;
            if (sound) beepSwap();
        }
        else {
            l.action = "No swap: " + std::to_string(l.arr[l.j]) + " <= " + std::to_string(l.arr[l.j + 1]);
        }
        l.j++;
    }
    else { l.j = 0;l.i++; }
    if (l.totalExp > 0) l.progress = std::min(1.f, (float)l.comparisons / (float)l.totalExp);
}

void stepSelection(Lane& l, bool sound) {
    int n = (int)l.arr.size();
    if (l.i >= n - 1) { if (!l.done && sound) beepDone(); l.done = true;l.progress = 1.f;return; }
    if (l.j == l.i) l.minIdx = l.i;
    if (l.j < n) {
        l.h1 = l.minIdx;l.h2 = l.j;l.comparisons++;
        if (l.arr[l.j] < l.arr[l.minIdx]) {
            l.minIdx = l.j;
            l.action = "New min: " + std::to_string(l.arr[l.minIdx]);
        }
        else {
            l.action = "Scanning, min=" + std::to_string(l.arr[l.minIdx]);
        }
        l.j++;
    }
    else {
        if (l.minIdx != l.i) {
            std::swap(l.arr[l.i], l.arr[l.minIdx]);l.swaps++;
            l.action = "Placed min at pos " + std::to_string(l.i);
            if (sound) beepSwap();
        }
        l.i++;l.j = l.i;
    }
    if ((int)l.arr.size() > 1)
        l.progress = std::min(1.f, (float)l.i / (float)((int)l.arr.size() - 1));
}

void stepInsertion(Lane& l, bool sound) {
    int n = (int)l.arr.size();
    if (l.i == 0) l.i = 1;
    if (l.i >= n) { if (!l.done && sound) beepDone(); l.done = true;l.progress = 1.f;return; }
    if (l.j == 0) l.j = l.i;
    if (l.j > 0 && l.arr[l.j] < l.arr[l.j - 1]) {
        l.h1 = l.j - 1;l.h2 = l.j;l.comparisons++;
        l.action = "Moving " + std::to_string(l.arr[l.j]) + " left";
        std::swap(l.arr[l.j], l.arr[l.j - 1]);l.swaps++;l.j--;
        if (sound) beepSwap();
    }
    else {
        if (l.j > 0) { l.comparisons++;l.action = "Correct position found"; }
        l.i++;l.j = l.i;
    }
    l.progress = std::min(1.f, (float)l.i / (float)n);
}

void stepQuick(Lane& l, bool sound) {
    if (!l.partitioning) {
        if (l.stk.empty()) { if (!l.done && sound) beepDone(); l.done = true;l.progress = 1.f;return; }
        auto r = l.stk.back();l.stk.pop_back();
        l.lo = r.first;l.hi = r.second;
        if (l.lo >= l.hi) return;
        l.pivot = l.arr[l.hi];
        l.qi = l.lo - 1;l.qj = l.lo;
        l.partitioning = true;
        l.action = "Pivot: " + std::to_string(l.pivot);
        return;
    }
    if (l.qj < l.hi) {
        l.h1 = l.qj;l.h2 = l.hi;l.comparisons++;
        if (l.arr[l.qj] <= l.pivot) {
            l.qi++;
            if (l.qi != l.qj) {
                std::swap(l.arr[l.qi], l.arr[l.qj]);l.swaps++;
                l.action = "Swap: " + std::to_string(l.arr[l.qi]) + " <= pivot";
                if (sound) beepSwap();
            }
            else {
                l.action = "Keep: " + std::to_string(l.arr[l.qj]) + " <= pivot";
            }
        }
        else {
            l.action = "Skip: " + std::to_string(l.arr[l.qj]) + " > pivot";
        }
        l.qj++;
    }
    else {
        std::swap(l.arr[l.qi + 1], l.arr[l.hi]);l.swaps++;
        if (sound) beepSwap();
        int p = l.qi + 1;
        l.action = "Pivot placed at pos " + std::to_string(p);
        if (p + 1 <= l.hi) l.stk.push_back({ p + 1,l.hi });
        if (l.lo <= p - 1) l.stk.push_back({ l.lo,p - 1 });
        l.partitioning = false;
    }
    if (l.totalExp > 0) l.progress = std::min(1.f, (float)l.comparisons / (float)l.totalExp);
}

void doStep(Lane& l, bool sound = false) {
    if (l.done) return;
    if (l.type == BUBBLE)         stepBubble(l, sound);
    else if (l.type == SELECTION) stepSelection(l, sound);
    else if (l.type == INSERTION) stepInsertion(l, sound);
    else                       stepQuick(l, sound);
}

void drawLane(sf::RenderWindow& w, Lane& l, float top, float lH, sf::Font& f, bool showAction) {
    sf::RectangleShape bg(sf::Vector2f(976.f, lH - 6.f));
    bg.setPosition({ 12.f,top + 3.f });
    bg.setFillColor(sf::Color(18, 27, 44));
    bg.setOutlineColor(l.done ? sf::Color(35, 170, 60) : sf::Color(40, 55, 80));
    bg.setOutlineThickness(1.5f);
    w.draw(bg);

    float ix = 18.f, my = top + lH / 2.f;

    sf::Text nm(f, l.name, 14);
    nm.setFillColor(l.done ? sf::Color(45, 205, 65) : l.color);
    nm.setPosition({ ix,my - 30.f });
    w.draw(nm);

    sf::Text cx(f, l.complexity, 12);
    cx.setFillColor(sf::Color(120, 122, 148));
    cx.setPosition({ ix,my - 12.f });
    w.draw(cx);

    sf::Text ct(f, "C:" + std::to_string(l.comparisons) + "  S:" + std::to_string(l.swaps), 12);
    ct.setFillColor(sf::Color(85, 165, 105));
    ct.setPosition({ ix,my + 4.f });
    w.draw(ct);

    float pbW = 160.f;
    sf::RectangleShape pbBg(sf::Vector2f(pbW, 5.f));
    pbBg.setPosition({ ix,my + 22.f });
    pbBg.setFillColor(sf::Color(30, 32, 52));
    w.draw(pbBg);

    if (l.progress > 0.f) {
        sf::RectangleShape pbF(sf::Vector2f(pbW * l.progress, 5.f));
        pbF.setPosition({ ix,my + 22.f });
        pbF.setFillColor(l.done ? sf::Color(35, 170, 60) : l.color);
        w.draw(pbF);
    }

    sf::Text pct(f, std::to_string((int)(l.progress * 100)) + "%", 11);
    pct.setFillColor(sf::Color(140, 142, 162));
    pct.setPosition({ ix + pbW + 5.f,my + 18.f });
    w.draw(pct);

    if (l.done) {
        sf::Text dn(f, "DONE", 11);
        dn.setFillColor(sf::Color(35, 190, 60));
        dn.setPosition({ ix,my + 34.f });
        w.draw(dn);
    }

    if (showAction && !l.action.empty()) {
        sf::Text ac(f, l.action, 11);
        ac.setFillColor(sf::Color(235, 185, 60));
        ac.setPosition({ ix,top + lH - 18.f });
        w.draw(ac);
    }

    int n = (int)l.arr.size();
    if (n == 0 || baseArr.empty()) return;
    float maxV = (float)*std::max_element(baseArr.begin(), baseArr.end());
    if (maxV == 0) maxV = 1;
    float barW = (790.f / n) - 4.f;
    float barH_area = lH - 10.f;

    for (int k = 0;k < n;k++) {
        float bH = (l.arr[k] / maxV) * barH_area;
        float bX = 195.f + k * (barW + 4.f);
        float bY = top + lH - bH - 4.f;
        sf::RectangleShape bar(sf::Vector2f(barW, bH));
        bar.setPosition({ bX,bY });
        sf::Color c = l.color;
        if (l.done)                 c = sf::Color(35, 185, 60);
        else if (k == l.h1 || k == l.h2) c = sf::Color(235, 65, 65);
        bar.setFillColor(c);
        w.draw(bar);
    }
}

struct Radix {
    std::vector<int> arr;
    std::queue<int> bkt[10];
    int place = 1, idx = 0;
    bool dist = true, done = false;
    int passNo = 1, actIdx = -1, actBkt = -1;

    void gen(int n = 8) {
        std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int> d(10, 399);
        arr.clear();
        for (int i = 0;i < n;i++) arr.push_back(d(rng));
    }
    void reset() {
        for (auto& b : bkt) while (!b.empty()) b.pop();
        place = 1;idx = 0;dist = true;done = false;
        passNo = 1;actIdx = -1;actBkt = -1;
    }
    void step(bool sound = false) {
        if (done) return;
        int mx = *max_element(arr.begin(), arr.end());
        if (place > mx) { done = true; if (sound) beepDone(); return; }
        actIdx = -1;actBkt = -1;
        if (dist) {
            if (idx < (int)arr.size()) {
                int d = (arr[idx] / place) % 10;
                bkt[d].push(arr[idx]);
                actIdx = idx;actBkt = d;idx++;
                if (sound) beepCompare();
            }
            else { dist = false;idx = 0; }
        }
        else {
            bool mv = false;
            for (int b = 0;b < 10;b++) {
                if (!bkt[b].empty()) {
                    arr[idx++] = bkt[b].front();bkt[b].pop();mv = true;break;
                }
            }
            if (sound && mv) beepSwap();
            if (!mv || idx >= (int)arr.size()) { place *= 10;idx = 0;dist = true;passNo++; }
        }
    }
};

bool drawSplash(sf::RenderWindow& w, sf::Font& f, float t) {
    w.clear(sf::Color(8, 9, 18));
    float a = std::min(255.f, t * 155.f);
    float sc = 0.85f + 0.15f * std::min(1.f, t / 1.4f);

    sf::Text t1(f, "DSA", 82);
    t1.setFillColor(sf::Color(70, 160, 255, (uint8_t)a));
    t1.setScale({ sc,sc });
    t1.setPosition({ (1000.f - t1.getLocalBounds().size.x * sc) / 2.f,190.f });
    w.draw(t1);

    sf::Text t2(f, "Visualizer", 46);
    t2.setFillColor(sf::Color(150, 200, 255, (uint8_t)std::min(255.f, a * 0.85f)));
    t2.setPosition({ (1000.f - t2.getLocalBounds().size.x) / 2.f,295.f });
    w.draw(t2);

    sf::Text t3(f, "Sorting  |  Radix Sort  |  Best vs Worst Case", 18);
    t3.setFillColor(sf::Color(85, 90, 130, (uint8_t)std::min(255.f, a * 0.6f)));
    t3.setPosition({ (1000.f - t3.getLocalBounds().size.x) / 2.f,365.f });
    w.draw(t3);

    if (t > 2.f) {
        sf::Text sk(f, "Click anywhere to continue...", 15);
        sk.setFillColor(sf::Color(65, 68, 95));
        sk.setPosition({ (1000.f - sk.getLocalBounds().size.x) / 2.f,465.f });
        w.draw(sk);
    }
    w.display();
    return t > 3.5f;
}

void drawMenu(sf::RenderWindow& w, sf::Font& f,
    sf::RectangleShape& b1, sf::Text& t1,
    sf::RectangleShape& b2, sf::Text& t2,
    sf::RectangleShape& b3, sf::Text& t3,
    sf::RectangleShape& b4, sf::Text& t4,
    float pulse)
{
    w.clear(sf::Color(10, 11, 20));
    uint8_t rv = (uint8_t)(70 + (int)(22 * pulse));
    uint8_t gv = (uint8_t)(150 + (int)(18 * pulse));
    sf::Text title(f, "DSA Visualizer", 52);
    title.setFillColor(sf::Color(rv, gv, 255));
    title.setPosition({ (1000.f - title.getLocalBounds().size.x) / 2.f,40.f });
    w.draw(title);

    sf::Text sub(f, "Sorting Race  |  Step-by-Step  |  Radix Sort  |  Best vs Worst Case", 16);
    sub.setFillColor(sf::Color(75, 76, 108));
    sub.setPosition({ (1000.f - sub.getLocalBounds().size.x) / 2.f,106.f });
    w.draw(sub);

    sf::RectangleShape div(sf::Vector2f(480.f, 1.f));
    div.setPosition({ 260.f,133.f });
    div.setFillColor(sf::Color(38, 40, 62));
    w.draw(div);

    w.draw(b1);w.draw(t1);
    w.draw(b2);w.draw(t2);
    w.draw(b3);w.draw(t3);
    w.draw(b4);w.draw(t4);

    sf::Text ft(f, "Final Year Project  -  DSA  -  C++ SFML", 14);
    ft.setFillColor(sf::Color(45, 47, 70));
    ft.setPosition({ (1000.f - ft.getLocalBounds().size.x) / 2.f,648.f });
    w.draw(ft);
    w.display();
}

void drawResults(sf::RenderWindow& w, std::vector<Lane>& lanes, sf::Font& f, ArrMode arrMode) {
    w.clear(sf::Color(10, 11, 20));

    sf::Text title(f, "Race Results", 32);
    title.setFillColor(sf::Color(85, 180, 255));
    title.setPosition({ (1000.f - title.getLocalBounds().size.x) / 2.f,12.f });
    w.draw(title);

    std::string modeStr = arrMode == RANDOM_ARR ? "Random Array" :
        arrMode == SORTED_ARR ? "Already Sorted Array (Best Case)" :
        "Reverse Sorted Array (Worst Case)";
    sf::Text modeTxt(f, "Input: " + modeStr, 15);
    modeTxt.setFillColor(arrMode == SORTED_ARR ? sf::Color(50, 180, 80) :
        arrMode == REVERSE_ARR ? sf::Color(200, 60, 60) :
        sf::Color(100, 102, 132));
    modeTxt.setPosition({ (1000.f - modeTxt.getLocalBounds().size.x) / 2.f,52.f });
    w.draw(modeTxt);

    sf::RectangleShape div(sf::Vector2f(960.f, 1.f));
    div.setPosition({ 20.f,80.f });
    div.setFillColor(sf::Color(38, 42, 65));
    w.draw(div);

    int maxOps = 1;
    for (auto& l : lanes) maxOps = std::max(maxOps, l.comparisons + l.swaps);

    std::vector<int> order = { 0,1,2,3 };
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        return(lanes[a].comparisons + lanes[a].swaps) < (lanes[b].comparisons + lanes[b].swaps);
        });

    float rowY = 90.f, rowH = 128.f;
    int rank = 1;
    sf::Color rankC[] = { sf::Color(255,208,0),sf::Color(188,188,188),
                       sf::Color(195,118,42),sf::Color(115,115,125) };

    for (int idx : order) {
        Lane& l = lanes[idx];
        int ops = l.comparisons + l.swaps;

        sf::RectangleShape row(sf::Vector2f(960.f, rowH - 6.f));
        row.setPosition({ 20.f,rowY + 3.f });
        row.setFillColor(sf::Color(16, 22, 38));
        row.setOutlineColor(rank == 1 ? sf::Color(255, 208, 0, 55) : sf::Color(32, 40, 60));
        row.setOutlineThickness(rank == 1 ? 2.f : 1.f);
        w.draw(row);

        sf::Text rk(f, "#" + std::to_string(rank), 26);
        rk.setFillColor(rankC[rank - 1]);
        rk.setPosition({ 30.f,rowY + 38.f });
        w.draw(rk);

        sf::Text nm(f, l.name, 20);
        nm.setFillColor(l.color);
        nm.setPosition({ 82.f,rowY + 12.f });
        w.draw(nm);

        sf::Text cx(f, "Avg: " + l.complexity, 14);
        cx.setFillColor(sf::Color(125, 127, 152));
        cx.setPosition({ 82.f,rowY + 42.f });
        w.draw(cx);

        sf::Text ct(f, "Comparisons: " + std::to_string(l.comparisons) + "    Swaps: " + std::to_string(l.swaps), 13);
        ct.setFillColor(sf::Color(88, 165, 105));
        ct.setPosition({ 82.f,rowY + 66.f });
        w.draw(ct);

        float bW = std::max(6.f, ((float)ops / (float)maxOps) * 560.f);
        sf::RectangleShape opBar(sf::Vector2f(bW, 20.f));
        opBar.setPosition({ 295.f,rowY + 96.f });
        opBar.setFillColor(l.color);
        w.draw(opBar);

        sf::Text opT(f, "Total: " + std::to_string(ops), 13);
        opT.setFillColor(sf::Color(205, 208, 220));
        opT.setPosition({ 300.f + bW,rowY + 99.f });
        w.draw(opT);

        rowY += rowH;rank++;
    }

    sf::RectangleShape ftBg(sf::Vector2f(1000.f, 44.f));
    ftBg.setPosition({ 0.f,656.f });
    ftBg.setFillColor(sf::Color(11, 13, 26));
    w.draw(ftBg);

    std::string insight = arrMode == SORTED_ARR ?
        "Sorted input: Insertion Sort wins! Best case O(n) - far fewer operations than others." :
        arrMode == REVERSE_ARR ?
        "Worst case: All O(n^2) algorithms struggle most. Quick Sort may also degrade!" :
        "Tip: Try Best Case or Worst Case buttons to see dramatic differences!";

    sf::Text ft(f, insight, 13);
    ft.setFillColor(sf::Color(70, 125, 190));
    ft.setPosition({ 20.f,666.f });
    w.draw(ft);
}

void drawRadix(sf::RenderWindow& w, Radix& r, sf::Font& f,
    int spd, bool paused,
    sf::RectangleShape& sB, sf::Text& sT,
    sf::RectangleShape& mB, sf::Text& mT,
    sf::RectangleShape& fB, sf::Text& fT,
    sf::RectangleShape& pB, sf::Text& pT,
    sf::RectangleShape& nB, sf::Text& nT)
{
    sf::RectangleShape hdr(sf::Vector2f(1000.f, 48.f));
    hdr.setPosition({ 0.f,50.f });
    hdr.setFillColor(sf::Color(14, 22, 48));
    w.draw(hdr);

    std::string ps = r.done ? "Sorting Complete!" :
        std::string(paused ? "[ PAUSED ]  " : "") +
        "Pass " + std::to_string(r.passNo) + "  |  " +
        std::string(r.dist ? "Distributing into queues..." : "Collecting from queues...");
    sf::Text hT(f, ps, 17);
    hT.setPosition({ 20.f,63.f });
    hT.setFillColor(r.done ? sf::Color(45, 205, 65) : paused ? sf::Color(250, 190, 45) : sf::Color(215, 218, 228));
    w.draw(hT);

    w.draw(sB);w.draw(sT);
    w.draw(mB);w.draw(mT);
    w.draw(fB);w.draw(fT);
    w.draw(pB);w.draw(pT);
    w.draw(nB);w.draw(nT);

    sf::Text aL(f, "Array", 14);
    aL.setPosition({ 20.f,152.f });
    aL.setFillColor(sf::Color(155, 158, 178));
    w.draw(aL);

    sf::RectangleShape aDiv(sf::Vector2f(960.f, 1.f));
    aDiv.setPosition({ 20.f,170.f });
    aDiv.setFillColor(sf::Color(42, 46, 72));
    w.draw(aDiv);

    int n = (int)r.arr.size();
    if (n == 0) return;
    float maxV = (float)*max_element(r.arr.begin(), r.arr.end());
    if (maxV == 0) maxV = 1;
    float bW = std::min(88.f, 900.f / n - 8.f);
    float sx = 40.f + (900.f - (bW + 8.f) * n) / 2.f;

    for (int i = 0;i < n;i++) {
        float bH = (r.arr[i] / maxV) * 98.f;
        float xp = sx + i * (bW + 8.f);
        sf::RectangleShape bar(sf::Vector2f(bW, bH));
        bar.setPosition({ xp,278.f - bH });
        bar.setFillColor(r.done ? sf::Color(35, 185, 60) : i == r.actIdx ? sf::Color(250, 110, 30) : sf::Color(60, 140, 205));
        w.draw(bar);
        sf::Text num(f, std::to_string(r.arr[i]), 13);
        float nw = num.getLocalBounds().size.x;
        num.setPosition({ xp + (bW - nw) / 2.f,282.f });
        num.setFillColor(i == r.actIdx ? sf::Color(250, 170, 65) : sf::Color(195, 198, 212));
        w.draw(num);
    }

    sf::Text qL(f, "Queues", 14);
    qL.setPosition({ 20.f,318.f });
    qL.setFillColor(sf::Color(155, 158, 178));
    w.draw(qL);

    sf::RectangleShape qDiv(sf::Vector2f(960.f, 1.f));
    qDiv.setPosition({ 20.f,336.f });
    qDiv.setFillColor(sf::Color(42, 46, 72));
    w.draw(qDiv);

    float bw2 = 91.f, bx = 18.f, btop = 344.f;
    for (int b = 0;b < 10;b++) {
        bool isA = (b == r.actBkt);
        sf::RectangleShape box(sf::Vector2f(bw2, 148.f));
        box.setPosition({ bx,btop });
        box.setFillColor(sf::Color(16, 21, 45));
        box.setOutlineColor(isA ? sf::Color(250, 150, 40) : sf::Color(55, 60, 125));
        box.setOutlineThickness(isA ? 2.f : 1.f);
        w.draw(box);
        sf::Text dl(f, std::to_string(b), 17);
        dl.setPosition({ bx + bw2 / 2.f - 7.f,btop + 4.f });
        dl.setFillColor(isA ? sf::Color(250, 190, 40) : sf::Color(205, 185, 60));
        w.draw(dl);
        sf::RectangleShape sep(sf::Vector2f(bw2, 1.f));
        sep.setPosition({ bx,btop + 24.f });
        sep.setFillColor(sf::Color(40, 45, 75));
        w.draw(sep);
        std::queue<int> tmp = r.bkt[b];
        int row = 0;
        while (!tmp.empty() && row < 4) {
            sf::Text it(f, std::to_string(tmp.front()), 13);
            float iw = it.getLocalBounds().size.x;
            it.setPosition({ bx + (bw2 - iw) / 2.f,btop + 28.f + row * 27.f });
            it.setFillColor(sf::Color(245, 155, 60));
            w.draw(it);
            tmp.pop();row++;
        }
        bx += bw2 + 8.f;
    }

    sf::RectangleShape fmBg(sf::Vector2f(1000.f, 46.f));
    fmBg.setPosition({ 0.f,654.f });
    fmBg.setFillColor(sf::Color(10, 14, 32));
    w.draw(fmBg);

    int d = (int)std::to_string((int)*max_element(r.arr.begin(), r.arr.end())).length();
    sf::Text fm(f,
        "Time Complexity:  O(d x n)     d=" + std::to_string(d) +
        " digits     n=" + std::to_string(n) +
        " elements     Total steps=" + std::to_string(d * n), 15);
    fm.setPosition({ 20.f,665.f });
    fm.setFillColor(sf::Color(75, 175, 255));
    w.draw(fm);
}

int main() {
    sf::RenderWindow window(sf::VideoMode({ 1000u,700u }), "DSA Visualizer");
    window.setFramerateLimit(60);
    beepStart();

    Screen cur = SPLASH;
    sf::Font font;
    font.openFromFile("C:/Windows/Fonts/arial.ttf");

    sf::Clock splashClk, pulseClk;
    ArrMode currentMode = RANDOM_ARR;
    ArrMode lastRaceMode = RANDOM_ARR;

    // Menu buttons
    float bX = 300.f, bW = 400.f, bH = 66.f, bGap = 86.f, bY = 162.f;
    sf::RectangleShape mb1 = mkBtn(bX, bY, bW, bH, sf::Color(36, 88, 155));
    sf::Text          mt1 = mkTxt(font, "Sorting Race", 28, sf::Color::White, 0, 0);
    centerText(mt1, mb1);

    sf::RectangleShape mb2 = mkBtn(bX, bY + bGap, bW, bH, sf::Color(30, 102, 62));
    sf::Text          mt2 = mkTxt(font, "Step-by-Step Mode", 24, sf::Color::White, 0, 0);
    centerText(mt2, mb2);

    sf::RectangleShape mb3 = mkBtn(bX, bY + bGap * 2, bW, bH, sf::Color(20, 70, 122));
    sf::Text          mt3 = mkTxt(font, "Radix Sort + Queue", 24, sf::Color::White, 0, 0);
    centerText(mt3, mb3);

    sf::RectangleShape mb4 = mkBtn(bX, bY + bGap * 3, bW, bH, sf::Color(115, 26, 26));
    sf::Text          mt4 = mkTxt(font, "Exit", 28, sf::Color::White, 0, 0);
    centerText(mt4, mb4);

    // Back + Results buttons
    sf::RectangleShape backBtn = mkBtn(12.f, 8.f, 138.f, 38.f, sf::Color(42, 45, 60));
    sf::Text          backTxt = mkTxt(font, "<- Menu", 17, sf::Color(195, 198, 212), 26.f, 16.f);

    sf::RectangleShape resBtn = mkBtn(766.f, 8.f, 222.f, 38.f, sf::Color(140, 96, 10));
    sf::Text          resTxt = mkTxt(font, "View Results ->", 17, sf::Color::White, 778.f, 16.f);

    // Race speed buttons
    sf::RectangleShape raceSlowBtn = mkBtn(165.f, 8.f, 78.f, 38.f, sf::Color(48, 122, 48));
    sf::Text          raceSlowTxt = mkTxt(font, "Slow", 14, sf::Color::White, 0, 0);
    centerText(raceSlowTxt, raceSlowBtn);

    sf::RectangleShape raceMedBtn = mkBtn(251.f, 8.f, 88.f, 38.f, sf::Color(42, 45, 62));
    sf::Text          raceMedTxt = mkTxt(font, "Medium", 14, sf::Color::White, 0, 0);
    centerText(raceMedTxt, raceMedBtn);

    sf::RectangleShape raceFastBtn = mkBtn(347.f, 8.f, 78.f, 38.f, sf::Color(42, 45, 62));
    sf::Text          raceFastTxt = mkTxt(font, "Fast", 14, sf::Color::White, 0, 0);
    centerText(raceFastTxt, raceFastBtn);

    sf::RectangleShape raceNewBtn = mkBtn(445.f, 8.f, 118.f, 38.f, sf::Color(35, 68, 115));
    sf::Text          raceNewTxt = mkTxt(font, "New Array", 14, sf::Color::White, 0, 0);
    centerText(raceNewTxt, raceNewBtn);

    int raceSpd = 1;
    int raceSpdMs[3] = { 300,100,25 };
    auto updRaceSpd = [&]() {
        raceSlowBtn.setFillColor(raceSpd == 0 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        raceMedBtn.setFillColor(raceSpd == 1 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        raceFastBtn.setFillColor(raceSpd == 2 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        };
    updRaceSpd();

    // Array mode buttons
    sf::RectangleShape randBtn = mkBtn(165.f, 52.f, 98.f, 28.f, sf::Color(50, 95, 165));
    sf::Text          randTxt = mkTxt(font, "Random", 13, sf::Color::White, 0, 0);
    centerText(randTxt, randBtn);

    sf::RectangleShape sortedBtn = mkBtn(271.f, 52.f, 108.f, 28.f, sf::Color(30, 80, 45));
    sf::Text          sortedTxt = mkTxt(font, "Best Case", 13, sf::Color::White, 0, 0);
    centerText(sortedTxt, sortedBtn);

    sf::RectangleShape revBtn = mkBtn(387.f, 52.f, 118.f, 28.f, sf::Color(90, 30, 30));
    sf::Text          revTxt = mkTxt(font, "Worst Case", 13, sf::Color::White, 0, 0);
    centerText(revTxt, revBtn);

    sf::Text modeHint(font, "Average case: random input", 12);
    modeHint.setFillColor(sf::Color(150, 152, 172));
    modeHint.setPosition({ 515.f,57.f });

    auto updModeButtons = [&]() {
        randBtn.setFillColor(currentMode == RANDOM_ARR ? sf::Color(50, 95, 165) : sf::Color(35, 70, 118));
        sortedBtn.setFillColor(currentMode == SORTED_ARR ? sf::Color(40, 110, 60) : sf::Color(30, 80, 45));
        revBtn.setFillColor(currentMode == REVERSE_ARR ? sf::Color(120, 40, 40) : sf::Color(90, 30, 30));
        std::string hint = currentMode == SORTED_ARR ?
            "Best case: Insertion Sort shows O(n)!" :
            currentMode == REVERSE_ARR ?
            "Worst case: All O(n^2) algorithms struggle!" :
            "Average case: random input";
        modeHint.setString(hint);
        modeHint.setFillColor(currentMode == SORTED_ARR ? sf::Color(50, 200, 80) :
            currentMode == REVERSE_ARR ? sf::Color(220, 80, 80) :
            sf::Color(150, 152, 172));
        };
    updModeButtons();

    // Step mode buttons
    sf::RectangleShape stepSlowBtn = mkBtn(165.f, 8.f, 78.f, 38.f, sf::Color(48, 122, 48));
    sf::Text          stepSlowTxt = mkTxt(font, "Slow", 14, sf::Color::White, 0, 0);
    centerText(stepSlowTxt, stepSlowBtn);

    sf::RectangleShape stepMedBtn = mkBtn(251.f, 8.f, 88.f, 38.f, sf::Color(42, 45, 62));
    sf::Text          stepMedTxt = mkTxt(font, "Medium", 14, sf::Color::White, 0, 0);
    centerText(stepMedTxt, stepMedBtn);

    sf::RectangleShape stepFastBtn = mkBtn(347.f, 8.f, 78.f, 38.f, sf::Color(42, 45, 62));
    sf::Text          stepFastTxt = mkTxt(font, "Fast", 14, sf::Color::White, 0, 0);
    centerText(stepFastTxt, stepFastBtn);

    sf::RectangleShape stepNewBtn = mkBtn(445.f, 8.f, 118.f, 38.f, sf::Color(35, 68, 115));
    sf::Text          stepNewTxt = mkTxt(font, "New Array", 14, sf::Color::White, 0, 0);
    centerText(stepNewTxt, stepNewBtn);

    sf::RectangleShape stepNextBtn = mkBtn(580.f, 8.f, 130.f, 38.f, sf::Color(32, 105, 68));
    sf::Text          stepNextTxt = mkTxt(font, "Next Step", 14, sf::Color::White, 0, 0);
    centerText(stepNextTxt, stepNextBtn);

    sf::RectangleShape stepAutoBtn = mkBtn(718.f, 8.f, 125.f, 38.f, sf::Color(42, 45, 62));
    sf::Text          stepAutoTxt = mkTxt(font, "Auto Play", 14, sf::Color::White, 0, 0);
    centerText(stepAutoTxt, stepAutoBtn);

    int stepSpd = 1;
    int stepSpdMs[3] = { 400,180,40 };
    bool stepAuto = false;
    sf::Clock stepAutoClock;

    auto updStepSpd = [&]() {
        stepSlowBtn.setFillColor(stepSpd == 0 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        stepMedBtn.setFillColor(stepSpd == 1 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        stepFastBtn.setFillColor(stepSpd == 2 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        };
    updStepSpd();

    // Radix controls
    sf::RectangleShape rS = mkBtn(165.f, 106.f, 78.f, 28.f, sf::Color(48, 122, 48));
    sf::Text          rSt = mkTxt(font, "Slow", 13, sf::Color::White, 0, 0); centerText(rSt, rS);
    sf::RectangleShape rM = mkBtn(251.f, 106.f, 88.f, 28.f, sf::Color(42, 45, 62));
    sf::Text          rMt = mkTxt(font, "Medium", 13, sf::Color::White, 0, 0); centerText(rMt, rM);
    sf::RectangleShape rF = mkBtn(347.f, 106.f, 78.f, 28.f, sf::Color(42, 45, 62));
    sf::Text          rFt = mkTxt(font, "Fast", 13, sf::Color::White, 0, 0); centerText(rFt, rF);
    sf::RectangleShape rP = mkBtn(438.f, 106.f, 108.f, 28.f, sf::Color(42, 45, 62));
    sf::Text          rPt = mkTxt(font, "Pause", 13, sf::Color::White, 0, 0); centerText(rPt, rP);
    sf::RectangleShape rN = mkBtn(554.f, 106.f, 118.f, 28.f, sf::Color(35, 68, 115));
    sf::Text          rNt = mkTxt(font, "New Array", 13, sf::Color::White, 0, 0); centerText(rNt, rN);

    int rdxSpd = 1, rdxMs[3] = { 400,150,40 };
    bool rdxPaused = false;
    auto updRdx = [&]() {
        rS.setFillColor(rdxSpd == 0 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        rM.setFillColor(rdxSpd == 1 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        rF.setFillColor(rdxSpd == 2 ? sf::Color(48, 122, 48) : sf::Color(42, 45, 62));
        rP.setFillColor(rdxPaused ? sf::Color(140, 82, 10) : sf::Color(42, 45, 62));
        rPt.setString(rdxPaused ? "Resume" : "Pause");
        centerText(rPt, rP);
        };
    updRdx();

    // Lanes
    std::vector<Lane> raceLanes(4), stepLanes(4);
    auto initLanes = [&](std::vector<Lane>& lv) {
        lv[0] = { {},BUBBLE,   "Bubble Sort",   "O(n^2)",    sf::Color(72,192,220) };
        lv[1] = { {},SELECTION,"Selection Sort","O(n^2)",    sf::Color(245,200,52) };
        lv[2] = { {},INSERTION,"Insertion Sort","O(n^2)",    sf::Color(190,72,190) };
        lv[3] = { {},QUICK,    "Quick Sort",    "O(n log n)",sf::Color(72,210,120) };
        };
    initLanes(raceLanes);
    initLanes(stepLanes);

    auto initRace = [&](ArrMode mode) {
        currentMode = mode;
        lastRaceMode = mode;
        updModeButtons();
        baseArr = genArr(10, mode);
        for (auto& l : raceLanes) resetLane(l, baseArr);
        };

    auto initStep = [&]() {
        baseArr = genArr(8, RANDOM_ARR);
        for (auto& l : stepLanes) resetLane(l, baseArr);
        stepAuto = false;
        stepAutoBtn.setFillColor(sf::Color(42, 45, 62));
        };

    initRace(RANDOM_ARR);
    initStep();

    sf::Clock raceClk, rdxClk;
    Radix radix;
    radix.gen(8);

    sf::Text raceTitle = mkTxt(font, "Sorting Race  -  4 Algorithms, Same Array", 18, sf::Color(135, 190, 255), 0.f, 0.f);
    raceTitle.setPosition({ (1000.f - raceTitle.getLocalBounds().size.x) / 2.f, 92.f });

    sf::Text stepTitle = mkTxt(font, "Step-by-Step Mode  -  Control each step manually", 18, sf::Color(135, 250, 170), 0.f, 0.f);
    stepTitle.setPosition({ (1000.f - stepTitle.getLocalBounds().size.x) / 2.f, 52.f });

    sf::Text rdxTitle = mkTxt(font, "Radix Sort  -  Queue Visualizer", 18, sf::Color(135, 170, 255), 165.f, 14.f);

    while (window.isOpen()) {
        while (const std::optional ev = window.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) window.close();

            if (const auto* me = ev->getIf<sf::Event::MouseButtonPressed>()) {
                sf::Vector2f mp = window.mapPixelToCoords(me->position);

                if (cur == SPLASH && splashClk.getElapsedTime().asSeconds() > 2.f)
                    cur = MENU;

                if (cur == MENU) {
                    if (clicked(mb1, mp)) { beepClick();cur = RACE;initRace(RANDOM_ARR);raceClk.restart(); }
                    if (clicked(mb2, mp)) { beepClick();cur = STEP_MODE;initStep(); }
                    if (clicked(mb3, mp)) { beepClick();cur = RADIX;radix.gen(8);radix.reset();rdxClk.restart();rdxPaused = false;updRdx(); }
                    if (clicked(mb4, mp)) { beepClick();window.close(); }
                }

                if (cur != MENU && cur != SPLASH)
                    if (clicked(backBtn, mp)) cur = MENU;

                if (cur == RACE) {
                    if (clicked(raceSlowBtn, mp)) { raceSpd = 0;updRaceSpd(); }
                    if (clicked(raceMedBtn, mp)) { raceSpd = 1;updRaceSpd(); }
                    if (clicked(raceFastBtn, mp)) { raceSpd = 2;updRaceSpd(); }
                    if (clicked(raceNewBtn, mp)) { initRace(currentMode);raceClk.restart(); }
                    if (clicked(randBtn, mp)) { initRace(RANDOM_ARR);raceClk.restart(); }
                    if (clicked(sortedBtn, mp)) { initRace(SORTED_ARR);raceClk.restart(); }
                    if (clicked(revBtn, mp)) { initRace(REVERSE_ARR);raceClk.restart(); }
                    bool done = true;
                    for (auto& l : raceLanes) if (!l.done) done = false;
                    if (done && clicked(resBtn, mp)) cur = RESULTS;
                }

                if (cur == STEP_MODE) {
                    if (clicked(stepSlowBtn, mp)) { stepSpd = 0;updStepSpd(); }
                    if (clicked(stepMedBtn, mp)) { stepSpd = 1;updStepSpd(); }
                    if (clicked(stepFastBtn, mp)) { stepSpd = 2;updStepSpd(); }
                    if (clicked(stepNewBtn, mp)) { initStep(); }
                    if (clicked(stepNextBtn, mp) && !stepAuto)
                        for (auto& l : stepLanes) doStep(l, true);
                    if (clicked(stepAutoBtn, mp)) {
                        stepAuto = !stepAuto;
                        stepAutoBtn.setFillColor(stepAuto ? sf::Color(140, 80, 10) : sf::Color(42, 45, 62));
                        stepAutoClock.restart();
                    }
                }

                if (cur == RADIX) {
                    if (clicked(rS, mp)) { rdxSpd = 0;updRdx(); }
                    if (clicked(rM, mp)) { rdxSpd = 1;updRdx(); }
                    if (clicked(rF, mp)) { rdxSpd = 2;updRdx(); }
                    if (clicked(rP, mp)) { rdxPaused = !rdxPaused;updRdx(); }
                    if (clicked(rN, mp)) { radix.gen(8);radix.reset();rdxClk.restart();rdxPaused = false;updRdx(); }
                }
            }
        }

        if (cur == SPLASH) {
            if (drawSplash(window, font, splashClk.getElapsedTime().asSeconds()))
                cur = MENU;
        }
        else if (cur == MENU) {
            float p = (std::sin(pulseClk.getElapsedTime().asSeconds() * 1.8f) + 1.f) / 2.f;
            drawMenu(window, font, mb1, mt1, mb2, mt2, mb3, mt3, mb4, mt4, p);
        }
        else if (cur == RACE) {
            window.clear(sf::Color(9, 13, 22));
            if (raceClk.getElapsedTime().asMilliseconds() > raceSpdMs[raceSpd]) {
                raceClk.restart();
                for (auto& l : raceLanes) doStep(l, true);
            }
            float top = 158.f, lH = (700.f - top - 5.f) / 4.f;
            for (int k = 0;k < 4;k++) drawLane(window, raceLanes[k], top + k * lH, lH, font, false);

            window.draw(raceTitle);
            window.draw(backBtn);window.draw(backTxt);
            window.draw(raceSlowBtn);window.draw(raceSlowTxt);
            window.draw(raceMedBtn);window.draw(raceMedTxt);
            window.draw(raceFastBtn);window.draw(raceFastTxt);
            window.draw(raceNewBtn);window.draw(raceNewTxt);
            window.draw(randBtn);window.draw(randTxt);
            window.draw(sortedBtn);window.draw(sortedTxt);
            window.draw(revBtn);window.draw(revTxt);
            window.draw(modeHint);

            bool done = true;
            for (auto& l : raceLanes) if (!l.done) done = false;
            if (done) { window.draw(resBtn);window.draw(resTxt); }
            window.display();
        }
        else if (cur == STEP_MODE) {
            window.clear(sf::Color(9, 13, 22));
            if (stepAuto && stepAutoClock.getElapsedTime().asMilliseconds() > stepSpdMs[stepSpd]) {
                stepAutoClock.restart();
                for (auto& l : stepLanes) doStep(l, true);
            }
            float top = 84.f, lH = (700.f - top - 5.f) / 4.f;
            for (int k = 0;k < 4;k++) drawLane(window, stepLanes[k], top + k * lH, lH, font, true);
            window.draw(stepTitle);
            window.draw(backBtn);window.draw(backTxt);
            window.draw(stepSlowBtn);window.draw(stepSlowTxt);
            window.draw(stepMedBtn);window.draw(stepMedTxt);
            window.draw(stepFastBtn);window.draw(stepFastTxt);
            window.draw(stepNewBtn);window.draw(stepNewTxt);
            window.draw(stepNextBtn);window.draw(stepNextTxt);
            window.draw(stepAutoBtn);window.draw(stepAutoTxt);
            window.display();
        }
        else if (cur == RESULTS) {
            drawResults(window, raceLanes, font, lastRaceMode);
            window.draw(backBtn);window.draw(backTxt);
            window.display();
        }
        else if (cur == RADIX) {
            window.clear(sf::Color(9, 11, 20));
            window.draw(backBtn);window.draw(backTxt);
            window.draw(rdxTitle);
            if (!radix.done && !rdxPaused && rdxClk.getElapsedTime().asMilliseconds() > rdxMs[rdxSpd]) {
                rdxClk.restart();radix.step(true);
            }
            drawRadix(window, radix, font, rdxSpd, rdxPaused,
                rS, rSt, rM, rMt, rF, rFt, rP, rPt, rN, rNt);
            window.display();
        }
    }
    return 0;
}
