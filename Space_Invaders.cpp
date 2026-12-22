// Space Invaders (Idea 33) - Left/Right move, Space shoot, P pause, R restart
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <gl/gl.h>
#include <gl/glut.h>
#define PI 3.14159f
const float WW = 160, WH = 120, PY = 6, DT = .016f;

struct Bu { float x, y, px, py, vx, vy; int on, o, k, pc; unsigned long long h; }; // o:0 player 1 enemy 2 power-up; k:0 normal 1 beam 2 homing (power-up: type)
struct Pa { float x, y, vx, vy, l; int on; };
struct Al { float x, y, sx, sy, ex, ey, cx, cy, dx, dy, t; int on, hp, r, c, dv, ph; };
struct Ob { float x, y, t, cd, a; int on, hp, mx, bu; };
Bu B[128]; Pa P[300]; Al A[40]; Ob boss, ufo; unsigned char S[4][18][24];
float pX = 80, pV, inv, T[4], fx, fy, fd, sT, dT;   // T: double, shield, beam, homing timers
int kL, kR, lives = 3, score, best, lv = 1, tot, st, pz;   // st: 0 play, 1 over, 2 win
const float RC[5][3] = { {1,.2f,.2f},{1,.5f,0},{1,1,0},{0,.9f,.2f},{.2f,.5f,1} };
const char* M[5][5] = { {"11111111","11111111","11111111","11111111","11111111"},
 {"01111110","11111111","11011011","11111111","01111110"}, {"10111101","11111111","01111110","11111111","10100101"},
 {"00111100","01111110","11111111","01111110","00111100"}, {"00000000","00000000","00000000","00000000","00000000"} };

float R() { return rand() / (float)RAND_MAX; }
void Add(int n) { score += n; if (score > best) best = score; }
void Boom(float x, float y, int n) {
    for (int i = 0, k = 0; i < 300 && k < n; i++) if (!P[i].on) { float a = R() * 6.28f, s = 8 + R() * 40; P[i] = Pa{ x, y, cosf(a) * s, sinf(a) * s, .5f, 1 }; k++; }
}
Bu* Fire(int o, int k, float x, float y, float vx, float vy) {
    for (int i = 0; i < 128; i++) if (!B[i].on) { B[i] = Bu{ x, y, x, y, vx, vy, 1, o, k, k == 1 ? 3 : 1, 0 }; return &B[i]; }
    return 0;
}
void Shel() { for (int i = 0; i < 4; i++) for (int y = 0; y < 18; y++) for (int x = 0; x < 24; x++) S[i][y][x] = !(y < 7 && x >= 8 && x < 16) && !(y > 15 && (x < 2 || x > 21)); }
int HitS(Bu& b) {   // swept pixel test; carves a circular crater
    float dx = b.x - b.px, dy = b.y - b.py; int n = (int)(fmaxf(fabsf(dx), fabsf(dy)) * 2) + 1;
    for (int k = 1; k <= n; k++) {
        float x = b.px + dx * k / n, y = b.py + dy * k / n;
        for (int i = 0; i < 4; i++) {
            int ix = (int)floorf(x - 20 - i * 36), iy = (int)floorf(y - 22);
            if (ix >= 0 && ix < 24 && iy >= 0 && iy < 18 && S[i][iy][ix]) {
                float r = b.o ? 3.f : 2.5f;
                for (int yy = 0; yy < 18; yy++) for (int xx = 0; xx < 24; xx++) { float a = 20 + i * 36 + xx + .5f - x, c = 22 + yy + .5f - y; if (a * a + c * c <= r * r) S[i][yy][xx] = 0; }
                return 1;
            }
        }
    }
    return 0;
}
int Seg(float x0, float y0, float x1, float y1, float rx, float ry, float w, float h) {   // segment vs rectangle
    float t0 = 0, t1 = 1, d[4] = { x0 - x1, x1 - x0, y0 - y1, y1 - y0 }, q[4] = { x0 - rx, rx + w - x0, y0 - ry, ry + h - y0 };
    for (int i = 0; i < 4; i++) {
        if (d[i] == 0) { if (q[i] < 0) return 0; }
        else { float t = q[i] / d[i]; if (d[i] < 0) { if (t > t1) return 0; if (t > t0) t0 = t; } else { if (t < t0) return 0; if (t < t1) t1 = t; } }
    }
    return 1;
}
int Hit(Bu& b, float x, float y, float w, float h, int id) {
    if ((b.h >> id) & 1) return 0;
    if (!Seg(b.px, b.py, b.x, b.y, x - .6f, y - .6f, w + 1.2f, h + 1.2f)) return 0;
    b.h |= 1ULL << id; if (--b.pc <= 0) b.on = 0; return 1;
}
int Near(float x, float y, float& tx, float& ty) {
    float bd = 1e18f; int f = 0;
    auto t = [&](float cx, float cy) { float d = (cx - x) * (cx - x) + (cy - y) * (cy - y); if (d < bd) { bd = d; tx = cx; ty = cy; f = 1; } };
    for (auto& a : A) if (a.on) t(a.x + 4, a.y + 3.5f);
    if (boss.on) t(boss.x, boss.y + 7);
    if (ufo.on) t(ufo.x, 109);
    return f;
}
void Lvl() {
    memset(B, 0, sizeof B); ufo.on = 0; ufo.t = 10 + R() * 10; fx = 20; fy = 100 - 3.f * (lv - 1); fd = 1; sT = 1.5f; dT = 4; tot = 0;
    for (int i = 0; i < 40; i++) { Al& a = A[i]; a = Al{}; a.r = i / 8; a.c = i % 8; a.on = M[lv - 1][a.r][a.c] == '1'; a.hp = a.r ? 1 : 2; tot += a.on; }
    boss = Ob{}; boss.on = lv == 5; boss.hp = boss.mx = 50; boss.x = 80; boss.y = 86; boss.cd = 1.5f; Shel();
}
void Reset() { score = 0; lives = 3; lv = 1; pX = 80; inv = 0; memset(T, 0, sizeof T); st = pz = 0; Lvl(); }
void HitP() { if (inv > 0 || T[1] > 0 || st) return; if (--lives <= 0) st = 1; inv = 1.5f; Boom(pX, PY + 3, 25); }
void Kill(Al& a) { a.on = 0; Add(10); Boom(a.x + 4, a.y + 3, 12); }
void Aim(float x, float y) {   // predictive aim; accuracy grows with level
    float s = 55 + 5.f * lv, ac = fminf(.95f, .3f + .13f * lv), t = hypotf(pX - x, PY - y) / s;
    float dx = pX + pV * t * ac + (R() * 2 - 1) * (1 - ac) * 25 - x, dy = PY - y, l = hypotf(dx, dy);
    Fire(1, 0, x, y, dx / l * s, dy / l * s);
}
void Shoot() {
    for (auto& b : B) if (b.on && !b.o) return;   // one player shot at a time
    int k = T[3] > 0 ? 2 : T[2] > 0 ? 1 : 0; float s = k == 2 ? 75.f : 120.f;
    if (T[0] > 0) { Fire(0, k, pX - 4, PY + 5, 0, s); Fire(0, k, pX + 4, PY + 5, 0, s); } else Fire(0, k, pX, PY + 5, 0, s);
}
float Bz(float u, float a, float b, float c, float d) { float v = 1 - u; return v * v * v * a + 3 * v * v * u * b + 3 * v * u * u * c + u * u * u * d; }

void Update() {
    if (st || pz) return;
    pV = (kR - kL) * 85.f; pX += pV * DT; if (pX < 6 || pX > WW - 6) { pX = pX < 6 ? 6.f : WW - 6; pV = 0; }
    inv -= DT; for (int i = 0; i < 4; i++) T[i] -= DT;
    int n = 0; float mn = 1e9f, mx = -1e9f;
    for (auto& a : A) if (a.on) { n++; if (!a.dv) { float s = fx + a.c * 14; mn = fminf(mn, s); mx = fmaxf(mx, s); } }
    if (tot && mx >= mn) {   // speed grows as aliens die; edges from survivors only
        float sp = (12 + 4.f * lv) * (1 + 3.5f * (1 - (float)n / tot));
        if ((fd > 0 && mx + 8 >= WW - 2) || (fd < 0 && mn <= 2)) { fd = -fd; fy -= 5; } else fx += fd * sp * DT;
    }
    for (auto& a : A) if (a.on) {
        if (!a.dv) { a.x = fx + a.c * 14; a.y = fy - a.r * 10; if (a.y <= 14) st = 1; }
        else {   // Bezier dive then return to slot
            a.t += DT; float tx = fx + a.c * 14, ty = fy - a.r * 10;
            if (a.ph == 0) { float u = a.t / 2.2f; if (u >= 1) { a.ph = 1; a.t = 0; a.sx = a.x = a.ex; a.sy = a.y = a.ey; } else { a.x = Bz(u, a.sx, a.cx, a.dx, a.ex); a.y = Bz(u, a.sy, a.cy, a.dy, a.ey); } }
            else { float u = a.t / 1.6f, s = u * u * (3 - 2 * u); if (u >= 1) { a.dv = 0; a.x = tx; a.y = ty; } else { a.x = a.sx + (tx - a.sx) * s; a.y = a.sy + (ty - a.sy) * s; } }
            if (a.x < pX + 6 && a.x + 8 > pX - 6 && a.y < PY + 6 && a.y + 7 > PY) { Kill(a); HitP(); }
        }
    }
    if ((dT -= DT) <= 0 && !boss.on && n) {
        dT = fmaxf(1.5f, 5 - .6f * lv);
        for (int k = 0; k < 20; k++) { Al& a = A[rand() % 40]; if (a.on && !a.dv) { a.dv = 1; a.ph = 0; a.t = 0; a.sx = a.x; a.sy = a.y; a.cx = a.x + R() * 80 - 40; a.cy = a.y - 35; a.dx = pX + R() * 60 - 30; a.dy = 40; a.ex = pX; a.ey = 12; break; } }
    }
    if ((sT -= DT) <= 0 && n) {   // only the lowest alien in a column shoots
        sT = fmaxf(.35f, 1.3f - .17f * lv) * (.6f + .8f * R()); int c0 = rand() % 8;
        for (int k = 0; k < 8; k++) {
            Al* lo = 0; for (int r = 0; r < 5; r++) { Al& a = A[r * 8 + (c0 + k) % 8]; if (a.on && !a.dv && (!lo || a.y < lo->y)) lo = &a; }
            if (lo) { Aim(lo->x + 4, lo->y); break; }
        }
    }
    if (boss.on) {   // 3 attack phases
        boss.t += DT; boss.x = 80 + 55 * sinf(boss.t * .7f); boss.cd -= DT;
        int ph = boss.hp * 3 > boss.mx * 2 ? 0 : boss.hp * 3 > boss.mx ? 1 : 2;
        if (ph == 0 && boss.cd <= 0) { boss.cd = 1.3f; for (int k = -2; k <= 2; k++) { float a = -PI / 2 + k * .28f; Fire(1, 0, boss.x, boss.y, cosf(a) * 50, sinf(a) * 50); } }
        if (ph == 1) { if (boss.cd <= 0) { boss.cd = 2; boss.bu = 4; boss.a = 0; } if (boss.bu > 0 && (boss.a -= DT) <= 0) { Aim(boss.x, boss.y); boss.a = .12f; boss.bu--; } }
        if (ph == 2) { boss.a += DT * 2.2f; if (boss.cd <= 0) { boss.cd = .12f; float a = -PI / 2 + sinf(boss.a); Fire(1, 0, boss.x, boss.y, cosf(a) * 55, sinf(a) * 55); } }
    }
    if (!ufo.on && (ufo.t -= DT) <= 0) { ufo.on = 1; ufo.a = (rand() & 1) ? 1.f : -1.f; ufo.x = ufo.a > 0 ? -12.f : WW + 12; ufo.t = 15 + R() * 10; }
    if (ufo.on) { ufo.x += ufo.a * 38 * DT; if (ufo.x < -14 || ufo.x > WW + 14) ufo.on = 0; }

    for (auto& b : B) if (b.on) {   // bullet pool + swept collision
        b.px = b.x; b.py = b.y;
        if (b.k == 2 && !b.o) {   // homing, limited turn rate
            float tx, ty;
            if (Near(b.x, b.y, tx, ty)) {
                float c = atan2f(b.vy, b.vx), d = atan2f(ty - b.y, tx - b.x) - c, m = 3 * DT;
                while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI;
                c += fmaxf(-m, fminf(m, d)); b.vx = cosf(c) * 75; b.vy = sinf(c) * 75;
            }
        }
        b.x += b.vx * DT; b.y += b.vy * DT;
        if (b.x < 0 || b.x > WW || b.y < 0 || b.y > WH) { b.on = 0; continue; }
        if (b.o == 2) { if (fabsf(b.x - pX) < 8.5f && b.y < PY + 6 && b.y + 5 > PY) { b.on = 0; T[b.k] = 10; } continue; }
        if ((b.o || !b.k) && HitS(b)) { b.on = 0; continue; }
        if (b.o) { if (Seg(b.px, b.py, b.x, b.y, pX - 6.6f, PY - .6f, 13.2f, 7.2f)) { b.on = 0; HitP(); } continue; }
        for (int j = 0; j < 40 && b.on; j++) { Al& a = A[j]; if (a.on && Hit(b, a.x, a.y, 8, 7, j)) { if (--a.hp <= 0) Kill(a); else Boom(a.x + 4, a.y + 3, 4); } }
        if (b.on && boss.on && Hit(b, boss.x - 18, boss.y, 36, 14, 40)) { Add(5); if (--boss.hp <= 0) { boss.on = 0; Add(500); Boom(boss.x, boss.y + 7, 60); } }
        if (b.on && ufo.on && Hit(b, ufo.x - 6, 107, 12, 5, 41)) { ufo.on = 0; Add(100); Boom(ufo.x, 109, 20); Fire(2, rand() % 4, ufo.x, 107, 0, -25); }
    }
    for (auto& p : P) if (p.on) { p.x += p.vx * DT; p.y += p.vy * DT; if ((p.l -= DT) <= 0) p.on = 0; }
    if (!st && !n && !boss.on) { if (++lv > 5) st = 2; else Lvl(); }
}

void Tx(float x, float y, const char* s, void* f = GLUT_BITMAP_HELVETICA_12) { glRasterPos2f(x, y); for (; *s; s++) glutBitmapCharacter(f, *s); }
void Disp() {
    char s[96]; glClear(GL_COLOR_BUFFER_BIT);
    glBegin(GL_QUADS); glColor3f(.1f, .8f, .2f);
    for (int i = 0; i < 4; i++) for (int y = 0; y < 18; y++) for (int x = 0; x < 24; x++) if (S[i][y][x]) { float a = 20.f + i * 36 + x, b = 22.f + y; glVertex2f(a, b); glVertex2f(a + 1, b); glVertex2f(a + 1, b + 1); glVertex2f(a, b + 1); }
    glEnd();
    for (auto& a : A) if (a.on) {
        glColor3fv(RC[a.r]); glRectf(a.x, a.y, a.x + 8, a.y + 7);
        if (a.hp == 2) { glColor3f(1, 1, 1); glRectf(a.x, a.y + 6, a.x + 8, a.y + 7); }
        glColor3f(0, 0, 0); glRectf(a.x + 1.5f, a.y + 3, a.x + 3.2f, a.y + 5); glRectf(a.x + 4.8f, a.y + 3, a.x + 6.5f, a.y + 5);
    }
    if (boss.on) { glColor3f(.8f, .1f, .9f); glRectf(boss.x - 18, boss.y, boss.x + 18, boss.y + 14); glColor3f(1, .2f, .2f); glRectf(30, 103, 30 + 100.f * boss.hp / boss.mx, 105); }
    if (ufo.on) { glColor3f(1, 0, 1); glRectf(ufo.x - 6, 107, ufo.x + 6, 110); glRectf(ufo.x - 3, 110, ufo.x + 3, 112); }
    glColor3f(.1f, .9f, .2f);
    if (inv <= 0 || ((int)(inv * 10) & 1)) { glRectf(pX - 6, PY, pX + 6, PY + 3); glRectf(pX - 2.5f, PY + 3, pX + 2.5f, PY + 5); glRectf(pX - .7f, PY + 5, pX + .7f, PY + 7); }
    if (T[1] > 0) { glColor3f(0, 1, 1); glBegin(GL_LINE_LOOP); for (int i = 0; i < 24; i++) glVertex2f(pX + 9 * cosf(i * PI / 12), PY + 3 + 9 * sinf(i * PI / 12)); glEnd(); }
    for (auto& b : B) if (b.on) {
        if (b.o == 2) { glColor3f(1, 1, 1); glRectf(b.x - 2.5f, b.y, b.x + 2.5f, b.y + 5); glColor3f(0, 0, 0); char c[2] = { "DSPH"[b.k], 0 }; Tx(b.x - 1.2f, b.y + 1.2f, c); }
        else { if (b.o) glColor3f(1, 1, 1); else if (b.k == 1) glColor3f(0, 1, 1); else if (b.k == 2) glColor3f(1, .5f, 0); else glColor3f(1, 1, 0); glRectf(b.x - .7f, b.y - 1.5f, b.x + .7f, b.y + (b.k == 1 && !b.o ? 10.f : 1.5f)); }
    }
    glColor3f(1, .6f, .1f); for (auto& p : P) if (p.on) glRectf(p.x - .5f, p.y - .5f, p.x + .5f, p.y + .5f);
    glColor3f(1, 1, 1); sprintf(s, "SCORE %d  BEST %d  LEVEL %d/5  LIVES %d", score, best, lv > 5 ? 5 : lv, lives); Tx(3, 114, s);
    if (st || pz) {
        glColor3f(0, 0, 0); glRectf(40, 38, 120, 82); glColor3f(1, 1, 0);
        if (!st) Tx(70, 60, "PAUSED", GLUT_BITMAP_HELVETICA_18);
        else { Tx(62, 72, st == 1 ? "GAME OVER" : "YOU WIN!", GLUT_BITMAP_HELVETICA_18); sprintf(s, "Score %d | Best %d | Level %d", score, best, lv > 5 ? 5 : lv); Tx(50, 60, s); Tx(58, 48, "Press R to restart"); }
    }
    glutSwapBuffers();
}
void Tmr(int) { Update(); glutPostRedisplay(); glutTimerFunc(16, Tmr, 0); }
void Key(unsigned char k, int, int) {
    if (k == 27) exit(0);
    if (k == 'r' || k == 'R') Reset();
    if ((k == 'p' || k == 'P') && !st) pz = !pz;
    if (k == ' ' && !st && !pz) Shoot();
}
void Sp(int k, int, int) { if (k == GLUT_KEY_LEFT) kL = 1; if (k == GLUT_KEY_RIGHT) kR = 1; }
void SpUp(int k, int, int) { if (k == GLUT_KEY_LEFT) kL = 0; if (k == GLUT_KEY_RIGHT) kR = 0; }

int main(int argc, char* argv[]) {
    srand((unsigned)time(0)); glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA); glutInitWindowPosition(100, 100); glutInitWindowSize(800, 600);
    glutCreateWindow("Space Invaders");
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0, WW, 0, WH); glMatrixMode(GL_MODELVIEW);
    glutIgnoreKeyRepeat(1); glutDisplayFunc(Disp); glutKeyboardFunc(Key); glutSpecialFunc(Sp); glutSpecialUpFunc(SpUp);
    glutTimerFunc(16, Tmr, 0); Reset(); glutMainLoop();
}
## 🎮 Source Code

```cpp
// Space Invaders (Idea 33) - Left/Right move, Space shoot, P pause, R restart
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <gl/gl.h>
#include <gl/glut.h>
#define PI 3.14159f
const float WW = 160, WH = 120, PY = 6, DT = .016f;

struct Bu { float x, y, px, py, vx, vy; int on, o, k, pc; unsigned long long h; }; // o:0 player 1 enemy 2 power-up; k:0 normal 1 beam 2 homing (power-up: type)
struct Pa { float x, y, vx, vy, l; int on; };
struct Al { float x, y, sx, sy, ex, ey, cx, cy, dx, dy, t; int on, hp, r, c, dv, ph; };
struct Ob { float x, y, t, cd, a; int on, hp, mx, bu; };
Bu B[128]; Pa P[300]; Al A[40]; Ob boss, ufo; unsigned char S[4][18][24];
float pX = 80, pV, inv, T[4], fx, fy, fd, sT, dT;   // T: double, shield, beam, homing timers
int kL, kR, lives = 3, score, best, lv = 1, tot, st, pz;   // st: 0 play, 1 over, 2 win
const float RC[5][3] = { {1,.2f,.2f},{1,.5f,0},{1,1,0},{0,.9f,.2f},{.2f,.5f,1} };
const char* M[5][5] = { {"11111111","11111111","11111111","11111111","11111111"},
 {"01111110","11111111","11011011","11111111","01111110"}, {"10111101","11111111","01111110","11111111","10100101"},
 {"00111100","01111110","11111111","01111110","00111100"}, {"00000000","00000000","00000000","00000000","00000000"} };

float R() { return rand() / (float)RAND_MAX; }
void Add(int n) { score += n; if (score > best) best = score; }
void Boom(float x, float y, int n) {
    for (int i = 0, k = 0; i < 300 && k < n; i++) if (!P[i].on) { float a = R() * 6.28f, s = 8 + R() * 40; P[i] = Pa{ x, y, cosf(a) * s, sinf(a) * s, .5f, 1 }; k++; }
}
Bu* Fire(int o, int k, float x, float y, float vx, float vy) {
    for (int i = 0; i < 128; i++) if (!B[i].on) { B[i] = Bu{ x, y, x, y, vx, vy, 1, o, k, k == 1 ? 3 : 1, 0 }; return &B[i]; }
    return 0;
}
void Shel() { for (int i = 0; i < 4; i++) for (int y = 0; y < 18; y++) for (int x = 0; x < 24; x++) S[i][y][x] = !(y < 7 && x >= 8 && x < 16) && !(y > 15 && (x < 2 || x > 21)); }
int HitS(Bu& b) {   // swept pixel test; carves a circular crater
    float dx = b.x - b.px, dy = b.y - b.py; int n = (int)(fmaxf(fabsf(dx), fabsf(dy)) * 2) + 1;
    for (int k = 1; k <= n; k++) {
        float x = b.px + dx * k / n, y = b.py + dy * k / n;
        for (int i = 0; i < 4; i++) {
            int ix = (int)floorf(x - 20 - i * 36), iy = (int)floorf(y - 22);
            if (ix >= 0 && ix < 24 && iy >= 0 && iy < 18 && S[i][iy][ix]) {
                float r = b.o ? 3.f : 2.5f;
                for (int yy = 0; yy < 18; yy++) for (int xx = 0; xx < 24; xx++) { float a = 20 + i * 36 + xx + .5f - x, c = 22 + yy + .5f - y; if (a * a + c * c <= r * r) S[i][yy][xx] = 0; }
                return 1;
            }
        }
    }
    return 0;
}
int Seg(float x0, float y0, float x1, float y1, float rx, float ry, float w, float h) {   // segment vs rectangle
    float t0 = 0, t1 = 1, d[4] = { x0 - x1, x1 - x0, y0 - y1, y1 - y0 }, q[4] = { x0 - rx, rx + w - x0, y0 - ry, ry + h - y0 };
    for (int i = 0; i < 4; i++) {
        if (d[i] == 0) { if (q[i] < 0) return 0; }
        else { float t = q[i] / d[i]; if (d[i] < 0) { if (t > t1) return 0; if (t > t0) t0 = t; } else { if (t < t0) return 0; if (t < t1) t1 = t; } }
    }
    return 1;
}
int Hit(Bu& b, float x, float y, float w, float h, int id) {
    if ((b.h >> id) & 1) return 0;
    if (!Seg(b.px, b.py, b.x, b.y, x - .6f, y - .6f, w + 1.2f, h + 1.2f)) return 0;
    b.h |= 1ULL << id; if (--b.pc <= 0) b.on = 0; return 1;
}
int Near(float x, float y, float& tx, float& ty) {
    float bd = 1e18f; int f = 0;
    auto t = [&](float cx, float cy) { float d = (cx - x) * (cx - x) + (cy - y) * (cy - y); if (d < bd) { bd = d; tx = cx; ty = cy; f = 1; } };
    for (auto& a : A) if (a.on) t(a.x + 4, a.y + 3.5f);
    if (boss.on) t(boss.x, boss.y + 7);
    if (ufo.on) t(ufo.x, 109);
    return f;
}
void Lvl() {
    memset(B, 0, sizeof B); ufo.on = 0; ufo.t = 10 + R() * 10; fx = 20; fy = 100 - 3.f * (lv - 1); fd = 1; sT = 1.5f; dT = 4; tot = 0;
    for (int i = 0; i < 40; i++) { Al& a = A[i]; a = Al{}; a.r = i / 8; a.c = i % 8; a.on = M[lv - 1][a.r][a.c] == '1'; a.hp = a.r ? 1 : 2; tot += a.on; }
    boss = Ob{}; boss.on = lv == 5; boss.hp = boss.mx = 50; boss.x = 80; boss.y = 86; boss.cd = 1.5f; Shel();
}
void Reset() { score = 0; lives = 3; lv = 1; pX = 80; inv = 0; memset(T, 0, sizeof T); st = pz = 0; Lvl(); }
void HitP() { if (inv > 0 || T[1] > 0 || st) return; if (--lives <= 0) st = 1; inv = 1.5f; Boom(pX, PY + 3, 25); }
void Kill(Al& a) { a.on = 0; Add(10); Boom(a.x + 4, a.y + 3, 12); }
void Aim(float x, float y) {   // predictive aim; accuracy grows with level
    float s = 55 + 5.f * lv, ac = fminf(.95f, .3f + .13f * lv), t = hypotf(pX - x, PY - y) / s;
    float dx = pX + pV * t * ac + (R() * 2 - 1) * (1 - ac) * 25 - x, dy = PY - y, l = hypotf(dx, dy);
    Fire(1, 0, x, y, dx / l * s, dy / l * s);
}
void Shoot() {
    for (auto& b : B) if (b.on && !b.o) return;   // one player shot at a time
    int k = T[3] > 0 ? 2 : T[2] > 0 ? 1 : 0; float s = k == 2 ? 75.f : 120.f;
    if (T[0] > 0) { Fire(0, k, pX - 4, PY + 5, 0, s); Fire(0, k, pX + 4, PY + 5, 0, s); } else Fire(0, k, pX, PY + 5, 0, s);
}
float Bz(float u, float a, float b, float c, float d) { float v = 1 - u; return v * v * v * a + 3 * v * v * u * b + 3 * v * u * u * c + u * u * u * d; }

void Update() {
    if (st || pz) return;
    pV = (kR - kL) * 85.f; pX += pV * DT; if (pX < 6 || pX > WW - 6) { pX = pX < 6 ? 6.f : WW - 6; pV = 0; }
    inv -= DT; for (int i = 0; i < 4; i++) T[i] -= DT;
    int n = 0; float mn = 1e9f, mx = -1e9f;
    for (auto& a : A) if (a.on) { n++; if (!a.dv) { float s = fx + a.c * 14; mn = fminf(mn, s); mx = fmaxf(mx, s); } }
    if (tot && mx >= mn) {   // speed grows as aliens die; edges from survivors only
        float sp = (12 + 4.f * lv) * (1 + 3.5f * (1 - (float)n / tot));
        if ((fd > 0 && mx + 8 >= WW - 2) || (fd < 0 && mn <= 2)) { fd = -fd; fy -= 5; } else fx += fd * sp * DT;
    }
    for (auto& a : A) if (a.on) {
        if (!a.dv) { a.x = fx + a.c * 14; a.y = fy - a.r * 10; if (a.y <= 14) st = 1; }
        else {   // Bezier dive then return to slot
            a.t += DT; float tx = fx + a.c * 14, ty = fy - a.r * 10;
            if (a.ph == 0) { float u = a.t / 2.2f; if (u >= 1) { a.ph = 1; a.t = 0; a.sx = a.x = a.ex; a.sy = a.y = a.ey; } else { a.x = Bz(u, a.sx, a.cx, a.dx, a.ex); a.y = Bz(u, a.sy, a.cy, a.dy, a.ey); } }
            else { float u = a.t / 1.6f, s = u * u * (3 - 2 * u); if (u >= 1) { a.dv = 0; a.x = tx; a.y = ty; } else { a.x = a.sx + (tx - a.sx) * s; a.y = a.sy + (ty - a.sy) * s; } }
            if (a.x < pX + 6 && a.x + 8 > pX - 6 && a.y < PY + 6 && a.y + 7 > PY) { Kill(a); HitP(); }
        }
    }
    if ((dT -= DT) <= 0 && !boss.on && n) {
        dT = fmaxf(1.5f, 5 - .6f * lv);
        for (int k = 0; k < 20; k++) { Al& a = A[rand() % 40]; if (a.on && !a.dv) { a.dv = 1; a.ph = 0; a.t = 0; a.sx = a.x; a.sy = a.y; a.cx = a.x + R() * 80 - 40; a.cy = a.y - 35; a.dx = pX + R() * 60 - 30; a.dy = 40; a.ex = pX; a.ey = 12; break; } }
    }
    if ((sT -= DT) <= 0 && n) {   // only the lowest alien in a column shoots
        sT = fmaxf(.35f, 1.3f - .17f * lv) * (.6f + .8f * R()); int c0 = rand() % 8;
        for (int k = 0; k < 8; k++) {
            Al* lo = 0; for (int r = 0; r < 5; r++) { Al& a = A[r * 8 + (c0 + k) % 8]; if (a.on && !a.dv && (!lo || a.y < lo->y)) lo = &a; }
            if (lo) { Aim(lo->x + 4, lo->y); break; }
        }
    }
    if (boss.on) {   // 3 attack phases
        boss.t += DT; boss.x = 80 + 55 * sinf(boss.t * .7f); boss.cd -= DT;
        int ph = boss.hp * 3 > boss.mx * 2 ? 0 : boss.hp * 3 > boss.mx ? 1 : 2;
        if (ph == 0 && boss.cd <= 0) { boss.cd = 1.3f; for (int k = -2; k <= 2; k++) { float a = -PI / 2 + k * .28f; Fire(1, 0, boss.x, boss.y, cosf(a) * 50, sinf(a) * 50); } }
        if (ph == 1) { if (boss.cd <= 0) { boss.cd = 2; boss.bu = 4; boss.a = 0; } if (boss.bu > 0 && (boss.a -= DT) <= 0) { Aim(boss.x, boss.y); boss.a = .12f; boss.bu--; } }
        if (ph == 2) { boss.a += DT * 2.2f; if (boss.cd <= 0) { boss.cd = .12f; float a = -PI / 2 + sinf(boss.a); Fire(1, 0, boss.x, boss.y, cosf(a) * 55, sinf(a) * 55); } }
    }
    if (!ufo.on && (ufo.t -= DT) <= 0) { ufo.on = 1; ufo.a = (rand() & 1) ? 1.f : -1.f; ufo.x = ufo.a > 0 ? -12.f : WW + 12; ufo.t = 15 + R() * 10; }
    if (ufo.on) { ufo.x += ufo.a * 38 * DT; if (ufo.x < -14 || ufo.x > WW + 14) ufo.on = 0; }

    for (auto& b : B) if (b.on) {   // bullet pool + swept collision
        b.px = b.x; b.py = b.y;
        if (b.k == 2 && !b.o) {   // homing, limited turn rate
            float tx, ty;
            if (Near(b.x, b.y, tx, ty)) {
                float c = atan2f(b.vy, b.vx), d = atan2f(ty - b.y, tx - b.x) - c, m = 3 * DT;
                while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI;
                c += fmaxf(-m, fminf(m, d)); b.vx = cosf(c) * 75; b.vy = sinf(c) * 75;
            }
        }
        b.x += b.vx * DT; b.y += b.vy * DT;
        if (b.x < 0 || b.x > WW || b.y < 0 || b.y > WH) { b.on = 0; continue; }
        if (b.o == 2) { if (fabsf(b.x - pX) < 8.5f && b.y < PY + 6 && b.y + 5 > PY) { b.on = 0; T[b.k] = 10; } continue; }
        if ((b.o || !b.k) && HitS(b)) { b.on = 0; continue; }
        if (b.o) { if (Seg(b.px, b.py, b.x, b.y, pX - 6.6f, PY - .6f, 13.2f, 7.2f)) { b.on = 0; HitP(); } continue; }
        for (int j = 0; j < 40 && b.on; j++) { Al& a = A[j]; if (a.on && Hit(b, a.x, a.y, 8, 7, j)) { if (--a.hp <= 0) Kill(a); else Boom(a.x + 4, a.y + 3, 4); } }
        if (b.on && boss.on && Hit(b, boss.x - 18, boss.y, 36, 14, 40)) { Add(5); if (--boss.hp <= 0) { boss.on = 0; Add(500); Boom(boss.x, boss.y + 7, 60); } }
        if (b.on && ufo.on && Hit(b, ufo.x - 6, 107, 12, 5, 41)) { ufo.on = 0; Add(100); Boom(ufo.x, 109, 20); Fire(2, rand() % 4, ufo.x, 107, 0, -25); }
    }
    for (auto& p : P) if (p.on) { p.x += p.vx * DT; p.y += p.vy * DT; if ((p.l -= DT) <= 0) p.on = 0; }
    if (!st && !n && !boss.on) { if (++lv > 5) st = 2; else Lvl(); }
}

void Tx(float x, float y, const char* s, void* f = GLUT_BITMAP_HELVETICA_12) { glRasterPos2f(x, y); for (; *s; s++) glutBitmapCharacter(f, *s); }
void Disp() {
    char s[96]; glClear(GL_COLOR_BUFFER_BIT);
    glBegin(GL_QUADS); glColor3f(.1f, .8f, .2f);
    for (int i = 0; i < 4; i++) for (int y = 0; y < 18; y++) for (int x = 0; x < 24; x++) if (S[i][y][x]) { float a = 20.f + i * 36 + x, b = 22.f + y; glVertex2f(a, b); glVertex2f(a + 1, b); glVertex2f(a + 1, b + 1); glVertex2f(a, b + 1); }
    glEnd();
    for (auto& a : A) if (a.on) {
        glColor3fv(RC[a.r]); glRectf(a.x, a.y, a.x + 8, a.y + 7);
        if (a.hp == 2) { glColor3f(1, 1, 1); glRectf(a.x, a.y + 6, a.x + 8, a.y + 7); }
        glColor3f(0, 0, 0); glRectf(a.x + 1.5f, a.y + 3, a.x + 3.2f, a.y + 5); glRectf(a.x + 4.8f, a.y + 3, a.x + 6.5f, a.y + 5);
    }
    if (boss.on) { glColor3f(.8f, .1f, .9f); glRectf(boss.x - 18, boss.y, boss.x + 18, boss.y + 14); glColor3f(1, .2f, .2f); glRectf(30, 103, 30 + 100.f * boss.hp / boss.mx, 105); }
    if (ufo.on) { glColor3f(1, 0, 1); glRectf(ufo.x - 6, 107, ufo.x + 6, 110); glRectf(ufo.x - 3, 110, ufo.x + 3, 112); }
    glColor3f(.1f, .9f, .2f);
    if (inv <= 0 || ((int)(inv * 10) & 1)) { glRectf(pX - 6, PY, pX + 6, PY + 3); glRectf(pX - 2.5f, PY + 3, pX + 2.5f, PY + 5); glRectf(pX - .7f, PY + 5, pX + .7f, PY + 7); }
    if (T[1] > 0) { glColor3f(0, 1, 1); glBegin(GL_LINE_LOOP); for (int i = 0; i < 24; i++) glVertex2f(pX + 9 * cosf(i * PI / 12), PY + 3 + 9 * sinf(i * PI / 12)); glEnd(); }
    for (auto& b : B) if (b.on) {
        if (b.o == 2) { glColor3f(1, 1, 1); glRectf(b.x - 2.5f, b.y, b.x + 2.5f, b.y + 5); glColor3f(0, 0, 0); char c[2] = { "DSPH"[b.k], 0 }; Tx(b.x - 1.2f, b.y + 1.2f, c); }
        else { if (b.o) glColor3f(1, 1, 1); else if (b.k == 1) glColor3f(0, 1, 1); else if (b.k == 2) glColor3f(1, .5f, 0); else glColor3f(1, 1, 0); glRectf(b.x - .7f, b.y - 1.5f, b.x + .7f, b.y + (b.k == 1 && !b.o ? 10.f : 1.5f)); }
    }
    glColor3f(1, .6f, .1f); for (auto& p : P) if (p.on) glRectf(p.x - .5f, p.y - .5f, p.x + .5f, p.y + .5f);
    glColor3f(1, 1, 1); sprintf(s, "SCORE %d  BEST %d  LEVEL %d/5  LIVES %d", score, best, lv > 5 ? 5 : lv, lives); Tx(3, 114, s);
    if (st || pz) {
        glColor3f(0, 0, 0); glRectf(40, 38, 120, 82); glColor3f(1, 1, 0);
        if (!st) Tx(70, 60, "PAUSED", GLUT_BITMAP_HELVETICA_18);
        else { Tx(62, 72, st == 1 ? "GAME OVER" : "YOU WIN!", GLUT_BITMAP_HELVETICA_18); sprintf(s, "Score %d | Best %d | Level %d", score, best, lv > 5 ? 5 : lv); Tx(50, 60, s); Tx(58, 48, "Press R to restart"); }
    }
    glutSwapBuffers();
}
void Tmr(int) { Update(); glutPostRedisplay(); glutTimerFunc(16, Tmr, 0); }
void Key(unsigned char k, int, int) {
    if (k == 27) exit(0);
    if (k == 'r' || k == 'R') Reset();
    if ((k == 'p' || k == 'P') && !st) pz = !pz;
    if (k == ' ' && !st && !pz) Shoot();
}
void Sp(int k, int, int) { if (k == GLUT_KEY_LEFT) kL = 1; if (k == GLUT_KEY_RIGHT) kR = 1; }
void SpUp(int k, int, int) { if (k == GLUT_KEY_LEFT) kL = 0; if (k == GLUT_KEY_RIGHT) kR = 0; }

int main(int argc, char* argv[]) {
    srand((unsigned)time(0)); glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA); glutInitWindowPosition(100, 100); glutInitWindowSize(800, 600);
    glutCreateWindow("Space Invaders");
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0, WW, 0, WH); glMatrixMode(GL_MODELVIEW);
    glutIgnoreKeyRepeat(1); glutDisplayFunc(Disp); glutKeyboardFunc(Key); glutSpecialFunc(Sp); glutSpecialUpFunc(SpUp);
    glutTimerFunc(16, Tmr, 0); Reset(); glutMainLoop();
}
```
