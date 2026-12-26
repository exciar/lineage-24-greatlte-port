#include "VideoStabilizer.h"
#include <math.h>
#include <string.h>
#include <algorithm>
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#endif

// ---- measuring -------------------------------------------------------------------------------------------------------

void MotionEstimator::build(Pyramid &p, const uint8_t *y, int w, int h, int stride) {
    p.resize(4);  // 1/4, 1/8, 1/16, 1/32
    Level &l = p[0]; l.w = w / 4; l.h = h / 4; l.p.resize(l.w * l.h);
    for (int r = 0; r < l.h; r++) {
        const uint8_t *s0 = y + r * 4 * stride, *s1 = s0 + stride, *s2 = s1 + stride, *s3 = s2 + stride; uint8_t *d = &l.p[r * l.w];
        int c = 0;
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
        for (; c + 4 <= l.w; c += 4) {
            uint16x8_t a = vpaddlq_u8(vld1q_u8(s0 + c * 4)); a = vpadalq_u8(a, vld1q_u8(s1 + c * 4));
            a = vpadalq_u8(a, vld1q_u8(s2 + c * 4)); a = vpadalq_u8(a, vld1q_u8(s3 + c * 4));
            uint16x4_t b = vrshrn_n_u32(vpaddlq_u16(a), 4); uint8x8_t e = vmovn_u16(vcombine_u16(b, b));
            vst1_lane_u32((uint32_t *)(d + c), vreinterpret_u32_u8(e), 0);
        }
#endif
        for (; c < l.w; c++) { int t = 0; for (int i = 0; i < 4; i++) t += s0[c*4+i] + s1[c*4+i] + s2[c*4+i] + s3[c*4+i]; d[c] = (t + 8) >> 4; }
    }
    for (int k = 1; k < 4; k++) {
        const Level &a = p[k - 1]; Level &b = p[k]; b.w = a.w / 2; b.h = a.h / 2; b.p.resize(b.w * b.h);
        for (int r = 0; r < b.h; r++) for (int c = 0; c < b.w; c++) {
            const uint8_t *s = &a.p[2 * r * a.w + 2 * c]; b.p[r * b.w + c] = (s[0] + s[1] + s[a.w] + s[a.w + 1] + 2) >> 2; }
    }
}

// Gauss-Newton on the difference of both pictures. The picture may shift, turn, grow (walking forward) and tilt in perspective
// (the ground close to the camera moves faster); q holds the last ones: zoom, 2 stretches, 2 perspective terms, for a
// picture of half height 1. Only the movement of the centre is used later. Returns the share of points that fit.
double MotionEstimator::align(const Level &a, const Level &b, Motion &m, double *q, int N, int iterations, int step) {
    const int w = a.w, h = a.h; const float cx = w * 0.5f, cy = h * 0.5f, un = 2.f / h; double fit = 0;
    for (int it = 0; it < iterations; it++) {
        float H[8][8] = {{0}}, g[8] = {0}; double HH[8][9] = {{0}}; int n = 0, good = 0; const float ca = cos(m.a), sa = sin(m.a);
        const float z = q[0], s1 = q[1], s2 = q[2], p1 = q[3], p2 = q[4];
        for (int y = 2; y < h - 2; y += step) {
            for (int x = 2; x < w - 2; x += step) {
                const uint8_t *pa = &a.p[y * w + x]; float gx = (pa[1] - pa[-1]) * 0.5f, gy = (pa[w] - pa[-w]) * 0.5f;
                if (gx * gx + gy * gy < 9.f) continue;
                float dx = x - cx, dy = y - cy, X = dx * un, Y = dy * un, k0 = z + p1 * X + p2 * Y;
                float bx = cx + ca * dx - sa * dy + (float)m.x + (k0 + s1) * dx + s2 * dy, by = cy + sa * dx + ca * dy + (float)m.y + (k0 - s1) * dy + s2 * dx;
                int ix = (int)floorf(bx), iy = (int)floorf(by); if (ix < 1 || iy < 1 || ix >= w - 2 || iy >= h - 2) continue;
                float fx = bx - ix, fy = by - iy; const uint8_t *pb = &b.p[iy * w + ix];
                float v = (pb[0] * (1 - fx) + pb[1] * fx) * (1 - fy) + (pb[w] * (1 - fx) + pb[w + 1] * fx) * fy;
                // gradient: mean of both pictures, that converges faster
                float hx = (pb[1] - pb[0]) * (1 - fy) + (pb[w + 1] - pb[w]) * fy, hy = (pb[w] - pb[0]) * (1 - fx) + (pb[w + 1] - pb[1]) * fx;
                gx = (gx + hx) * 0.5f; gy = (gy + hy) * 0.5f;
                float e = v - pa[0], d = fabsf(e), k = 4.f + 0.35f * (fabsf(gx) + fabsf(gy)); n++;
                if (d > 3 * k) continue;  // something that moves by itself
                float u = d <= k ? 1.f : k / d; good += d <= k; float r = gx * X + gy * Y;
                const float J[8] = {gx, gy, gy * X - gx * Y, r, gx * X - gy * Y, gx * Y + gy * X, X * r, Y * r};
                for (int i = 0; i < N; i++) { float t = u * J[i]; for (int j = i; j < N; j++) H[i][j] += t * J[j]; g[i] += t * e; }
            }
            for (int i = 0; i < N; i++) { for (int j = i; j < N; j++) { HH[i][j] += H[i][j]; H[i][j] = 0; } HH[i][8] += g[i]; g[i] = 0; }
        }
        if (n < 60) return 0;
        fit = (double)good / n; double s[8];
        for (int i = 0; i < N; i++) { HH[i][i] += 1e-3 * HH[i][i] * (i > 1) + 1e-3; for (int j = 0; j < i; j++) HH[i][j] = HH[j][i]; }
        for (int i = 0; i < N; i++) {  // symmetric and positive: no pivot needed
            if (!(HH[i][i] > 1e-3)) return 0;
            for (int j = i + 1; j < N; j++) { double t = HH[j][i] / HH[i][i]; for (int c = i; c < N; c++) HH[j][c] -= t * HH[i][c]; HH[j][8] -= t * HH[i][8]; }
        }
        for (int i = N - 1; i >= 0; i--) { double t = HH[i][8]; for (int j = i + 1; j < N; j++) t -= HH[i][j] * s[j]; s[i] = t / HH[i][i]; }
        m.x -= s[0]; m.y -= s[1]; m.a -= s[2] * un; for (int i = 3; i < N; i++) q[i - 3] -= s[i] * un;
        double far = 0; for (int i = 2; i < N; i++) far += fabs(s[i]);
        if (fabs(s[0]) + fabs(s[1]) < 0.01 && far < 0.03) break;
    }
    return fit;
}

Motion MotionEstimator::next(const uint8_t *y, int w, int h, int stride) {
    Pyramid p; build(p, y, w, h, stride); Motion m; mOk = false;
    if (mPrev.size() == p.size() && mPrev[0].w == p[0].w && mPrev[0].h == p[0].h) {
        // from coarse to fine: unknowns, rounds and distance of the points for 1/4, 1/8, 1/16 and 1/32 of the size
        static const int N[4] = {8, 6, 4, 4}, rounds[4] = {2, 3, 4, 5}, step[4] = {3, 3, 2, 1}; double f = 0, q[5] = {0};
        for (int k = 3; k >= 0; k--) { if (k < 3) { m.x *= 2; m.y *= 2; } f = align(mPrev[k], p[k], m, q, N[k], rounds[k], step[k]); }
        mFit = f;
        m.x *= 4; m.y *= 4;
        mOk = f > 0.45 && fabs(m.x) < w * 0.12 && fabs(m.y) < h * 0.12 && fabs(m.a) < 0.1;
        // not measured (a sudden swing, something large in front): most likely it went on like before
        if (mOk) mMissed = 0; else { m = mLast; if (++mMissed > 3) m = Motion(); }
        mLast = m;
    }
    mPrev.swap(p); return m;
}

// ---- smoothing -------------------------------------------------------------------------------------------------------

// Frames can't be held back, so the smooth path only knows the past. It follows slowly while the picture has room to move and
// faster the closer it gets to its edge: small sways disappear and a pan starts and ends without a jerk.
static void follow(double p, double margin, double &s1, double &s2) {
    const double slow = 0.04, fast = 0.3; double u = std::min(1., fabs(s2 - p) / margin), a = slow + (fast - slow) * u * u;
    s1 += a * (p - s1); s2 += a * (s1 - s2);
}

// soft limit: never show the edge of the frame, and get there without a jerk. Does nothing up to 70 % of the way.
static double limit(double v, double m) { const double k = 0.7 * m, d = fabs(v) - k; return d <= 0 ? v : copysign(k + (m - k) * tanh(d / (m - k)), v); }

Motion PathSmoother::next(const Motion &m) {
    mPos.x += m.x; mPos.y += m.y; mPos.a += m.a; const double turn = 0.02; Motion c;
    follow(mPos.x, mMx, mS1.x, mS2.x); follow(mPos.y, mMy, mS1.y, mS2.y); follow(mPos.a, turn, mS1.a, mS2.a);
    c.x = limit(mS2.x - mPos.x, mMx); c.y = limit(mS2.y - mPos.y, mMy); c.a = limit(mS2.a - mPos.a, turn); return c;
}

// ---- drawing ---------------------------------------------------------------------------------------------------------

// One row: x and y in 1/65536 pixels. Within 8 pixels the row and its weight stay the same.
template <int CH> static void row(const uint8_t *src, int stride, uint8_t *dst, int w, int h, int n, int64_t sx, int64_t sy, int32_t dx, int32_t dy) {
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
    uint16_t st[8]; for (int i = 0; i < 8; i++) st[i] = (uint16_t)((dx * i) >> 7);
    const uint16x8_t steps = vld1q_u16(st); const uint8x8_t one = vdup_n_u8(1), low7 = vdup_n_u8(127), full = vdup_n_u8(128);
#endif
    for (int c = 0; c < n; c += 8) {
        int m = std::min(8, n - c); int64_t ym = sy + dy * (int64_t)4; int iy = (int)(ym >> 16), fy = (int)((ym >> 9) & 127);
        if (iy < 0) { iy = 0; fy = 0; } if (iy >= h - 1) { iy = h - 2; fy = 128; }
        const uint8_t *a = src + (ptrdiff_t)iy * stride, *b = a + stride;
        int x0 = (int)(sx >> 16), x1 = (int)((sx + (int64_t)dx * (m - 1)) >> 16);
        if (x0 >= 0 && x1 < w - 1) {
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
            if (m == 8 && x1 - x0 <= (CH == 1 ? 13 : 6) && (x0 + 16 / CH) <= w) {
                // positions relative to x0 with 9 bits behind the point
                uint16x8_t p = vaddq_u16(vdupq_n_u16((uint16_t)((sx - ((int64_t)x0 << 16)) >> 7)), steps);
                uint8x8_t t0 = vshrn_n_u16(p, 8); t0 = vshr_n_u8(t0, 1);
                uint8x8_t t1 = vadd_u8(t0, one), fx = vand_u8(vshrn_n_u16(p, 2), low7), gx = vsub_u8(full, fx), vy = vdup_n_u8(fy), wy = vdup_n_u8(128 - fy);
                if (CH == 1) {
                    uint8x16_t ra = vld1q_u8(a + x0), rb = vld1q_u8(b + x0); uint8x8x2_t qa = {{vget_low_u8(ra), vget_high_u8(ra)}}, qb = {{vget_low_u8(rb), vget_high_u8(rb)}};
                    uint8x8_t ua = vrshrn_n_u16(vmlal_u8(vmull_u8(vtbl2_u8(qa, t0), gx), vtbl2_u8(qa, t1), fx), 7), ub = vrshrn_n_u16(vmlal_u8(vmull_u8(vtbl2_u8(qb, t0), gx), vtbl2_u8(qb, t1), fx), 7);
                    vst1_u8(dst + c, vrshrn_n_u16(vmlal_u8(vmull_u8(ua, wy), ub, vy), 7));
                } else {
                    uint8x8x2_t ra = vld2_u8(a + 2 * x0), rb = vld2_u8(b + 2 * x0), o;
                    for (int k = 0; k < 2; k++) {
                        uint8x8_t ua = vrshrn_n_u16(vmlal_u8(vmull_u8(vtbl1_u8(ra.val[k], t0), gx), vtbl1_u8(ra.val[k], t1), fx), 7), ub = vrshrn_n_u16(vmlal_u8(vmull_u8(vtbl1_u8(rb.val[k], t0), gx), vtbl1_u8(rb.val[k], t1), fx), 7);
                        o.val[k] = vrshrn_n_u16(vmlal_u8(vmull_u8(ua, wy), ub, vy), 7); }
                    vst2_u8(dst + 2 * c, o);
                }
                sx += (int64_t)dx * 8; sy += (int64_t)dy * 8; continue;
            }
#endif
        }
        for (int i = 0; i < m; i++, sx += dx) {
            int x = (int)(sx >> 16), f = (int)((sx >> 9) & 127); if (x < 0) { x = 0; f = 0; } if (x >= w - 1) { x = w - 2; f = 128; }
            for (int k = 0; k < CH; k++) { int u = (a[x*CH+k] * (128 - f) + a[x*CH+CH+k] * f + 64) >> 7, v = (b[x*CH+k] * (128 - f) + b[x*CH+CH+k] * f + 64) >> 7; dst[(c+i)*CH+k] = (u * (128 - fy) + v * fy + 64) >> 7; }
        }
        sy += (int64_t)dy * 8;
    }
}

void warpRows(const uint8_t *sY, const uint8_t *sC, int ss, uint8_t *dY, uint8_t *dC, int ds, int w, int h, const Motion &m, double zoom, int y0, int y1) {
    // picture at p shall appear at R(a)(p - c) + c + shift, enlarged: look up the inverse
    const double iz = 1 / zoom, ca = cos(m.a) * iz, sa = sin(m.a) * iz; const double F = 65536;
    for (int pl = 0; pl < 2; pl++) {
        const int d = pl ? 2 : 1; const double cx = (w / d - 1) * 0.5, cy = (h / d - 1) * 0.5, mx = m.x / d, my = m.y / d;
        const double rx = mx * cos(m.a) + my * sin(m.a), ry = -mx * sin(m.a) + my * cos(m.a);
        for (int y = y0 / d; y < y1 / d; y++) {
            double u = -cx, v = y - cy, X = cx + ca * u + sa * v - rx, Y = cy - sa * u + ca * v - ry;
            if (pl) row<2>(sC, ss, dC + (ptrdiff_t)y * ds, w / 2, h / 2, w / 2, llrint(X * F), llrint(Y * F), (int32_t)lrint(ca * F), (int32_t)lrint(-sa * F));
            else row<1>(sY, ss, dY + (ptrdiff_t)y * ds, w, h, w, llrint(X * F), llrint(Y * F), (int32_t)lrint(ca * F), (int32_t)lrint(-sa * F));
        }
    }
}
