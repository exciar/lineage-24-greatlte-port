/*
 * Software video stabilization for NV12/NV21 frames.
 *
 * The optical stabilizer of the lens takes out the fast tremble of the hand. What is left are the
 * slower sways and steps. They are measured from the picture itself (the motion sensor would also
 * see what the lens has already corrected), the path of the camera is smoothed and each frame is
 * shifted, turned and slightly enlarged so that it follows the smooth path.
 */
#pragma once
#include <stdint.h>
#include <vector>

struct Motion { double x = 0, y = 0, a = 0; };  // shift in pixels of the full frame, turn in radians

class MotionEstimator {
public:
    // luma of the full frame; returns the motion of the picture since the last call
    Motion next(const uint8_t *y, int w, int h, int stride);
    void reset() { mPrev.clear(); mLast = Motion(); mMissed = 0; }
    bool ok() const { return mOk; }
    double fit() const { return mFit; }
private:
    struct Level { int w, h; std::vector<uint8_t> p; };
    typedef std::vector<Level> Pyramid;
    static void build(Pyramid &p, const uint8_t *y, int w, int h, int stride);
    static double align(const Level &a, const Level &b, Motion &m, double *q, int N, int iterations, int step);
    Pyramid mPrev;
    Motion mLast; int mMissed = 0; bool mOk = false; double mFit = 0;
};

class PathSmoother {
public:
    PathSmoother(double marginX, double marginY) : mMx(marginX), mMy(marginY) {}
    Motion next(const Motion &m);  // takes the motion of the newest frame, returns its correction
private:
    double mMx, mMy; Motion mPos, mS1, mS2;
};

// Draws src into dst, moved by m and enlarged by zoom around the centre. rows [y0,y1) of the luma plane (even numbers)
void warpRows(const uint8_t *srcY, const uint8_t *srcC, int srcStride, uint8_t *dstY, uint8_t *dstC, int dstStride,
              int w, int h, const Motion &m, double zoom, int y0, int y1);
