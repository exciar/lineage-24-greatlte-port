// test in.nv21 w h zoom lookahead [out.nv21] [shake]: stabilize a clip and measure the shake before and after
#include "VideoStabilizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <chrono>
using namespace std;
static double ms() { return chrono::duration<double, milli>(chrono::steady_clock::now().time_since_epoch()).count(); }
static void report(const char *n, const vector<Motion> &v) {  // v: motion from frame to frame
    double s[3] = {0}, j[3] = {0}, mx = 0; int c = 0;
    for (size_t i = 2; i < v.size(); i++) { double dx = v[i].x - v[i-1].x, dy = v[i].y - v[i-1].y, da = v[i].a - v[i-1].a; s[0] += v[i].x * v[i].x; s[1] += v[i].y * v[i].y; s[2] += v[i].a * v[i].a; j[0] += dx * dx; j[1] += dy * dy; j[2] += da * da; mx = max(mx, hypot(v[i].x, v[i].y)); c++; }
    printf("%-8s move/frame x %.2f y %.2f px, turn %.3f deg | jerk x %.2f y %.2f px, turn %.3f deg | largest %.1f px\n", n, sqrt(s[0]/c), sqrt(s[1]/c), sqrt(s[2]/c)*57.3, sqrt(j[0]/c), sqrt(j[1]/c), sqrt(j[2]/c)*57.3, mx); }
int main(int ac, char **av) {
    int w = atoi(av[2]), h = atoi(av[3]); double zoom = atof(av[4]); int la = atoi(av[5]); size_t fs = w * h * 3 / 2; double shake = ac > 7 ? atof(av[7]) : 0;
    vector<vector<uint8_t>> fr; FILE *f = fopen(av[1], "rb"); for (;;) { vector<uint8_t> b(fs); if (fread(b.data(), 1, fs, f) != fs) break; fr.push_back(b); } fclose(f);
    if (shake > 0) { srand(1); double px = 0, py = 0, pa = 0; for (size_t i = 0; i < fr.size(); i++) { double t = i / 30.; Motion m; // walking: 2 steps a second, sway, some tremble
            m.x = shake * (18 * sin(6.28 * 1.0 * t) + 6 * sin(6.28 * 2.3 * t + 1) + 1.5 * sin(6.28 * 6 * t)); m.y = shake * (14 * fabs(sin(3.14 * 2 * t)) + 5 * sin(6.28 * 1.4 * t) + 1.5 * sin(6.28 * 7 * t + 2)); m.a = shake * 0.008 * sin(6.28 * 1.1 * t + .5);
            vector<uint8_t> o(fs); warpRows(&fr[i][0], &fr[i][w*h], w, &o[0], &o[w*h], w, w, h, m, 1.1, 0, h); fr[i].swap(o); (void)px; (void)py; (void)pa; } }
    MotionEstimator e; vector<Motion> mv; double t0 = ms(); int bad = 0; for (auto &x : fr) { mv.push_back(e.next(&x[0], w, h, w)); bad += !e.ok(); } double t1 = ms();
    PathSmoother s((zoom - 1) / 2 * w / zoom * 0.9, (zoom - 1) / 2 * h / zoom * 0.9, la); vector<Motion> co; Motion c; for (auto &m : mv) { s.push(m); while (s.pop(c)) co.push_back(c); } while (s.pop(c, true)) co.push_back(c);
    double t2 = ms(); vector<vector<uint8_t>> out; double cm = 0; FILE *o = ac > 6 && strcmp(av[6], "-") ? fopen(av[6], "wb") : 0;
    for (size_t i = 0; i < fr.size(); i++) { vector<uint8_t> b(fs); warpRows(&fr[i][0], &fr[i][w*h], w, &b[0], &b[w*h], w, w, h, co[i], zoom, 0, h); if (o) fwrite(b.data(), 1, fs, o); out.push_back(b); cm = max(cm, max(fabs(co[i].x), fabs(co[i].y))); }
    double t3 = ms(); if (o) fclose(o); MotionEstimator e2; vector<Motion> m2; int bad2 = 0; for (auto &x : out) { m2.push_back(e2.next(&x[0], w, h, w)); bad2 += !e2.ok(); }
    printf("%zu frames, not measurable %d / %d, largest correction %.0f px; measure %.1f ms, draw %.1f ms a frame\n", fr.size(), bad, bad2, cm, (t1 - t0) / fr.size(), (t3 - t2) / fr.size()); report("before", mv); report("after", m2); }
