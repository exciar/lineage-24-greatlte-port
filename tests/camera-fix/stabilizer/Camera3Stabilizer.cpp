#define LOG_TAG "Camera3Stabilizer"
#include "Camera3Stabilizer.h"
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <hardware/gralloc.h>
#include <linux/ioctl.h>
#include <log/log.h>
#include <poll.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>
#include <algorithm>
#include <chrono>

namespace {
const double kZoom = 1.15;  // the enlargement hides the moving edges
const int kMaxWidth = 1920, kMaxHeight = 1088;

struct ion_fd_data { int handle; int fd; };
#define ION_IOC_SYNC _IOWR('I', 7, struct ion_fd_data)

double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Two-plane buffer of the Exynos gralloc: luma and chroma in a file each
struct Planes {
    uint8_t *p[2] = {}; size_t size[2] = {}; int fd[2] = {-1, -1}, stride = 0; int ion;
    explicit Planes(int ion) : ion(ion) {}
    bool map(buffer_handle_t h, int w, int height) {
        // words: magic, flags, size, ..., format, usage, stride, vertical stride (see u_gralloc_fallback.c of our Mesa)
        if (!h || h->numFds < 2 || h->numInts < 16) return false;
        const int *d = h->data; int s = d[17], vs = d[18]; if (s < w || s > w + 256 || vs < height || vs > height + 64) return false;
        stride = s; fd[0] = d[0]; fd[1] = d[1]; size[0] = (size_t)s * height; size[1] = (size_t)s * height / 2;
        sync();
        for (int i = 0; i < 2; i++) { void *m = mmap(nullptr, size[i], PROT_READ | PROT_WRITE, MAP_SHARED, fd[i], 0); if (m == MAP_FAILED) return false; p[i] = (uint8_t *)m; }
        return true;
    }
    void sync() { for (int i = 0; i < 2; i++) if (fd[i] >= 0) { ion_fd_data a = {0, fd[i]}; ioctl(ion, ION_IOC_SYNC, &a); } }
    void unmap() { bool any = p[0] && p[1]; for (int i = 0; i < 2; i++) if (p[i]) { munmap(p[i], size[i]); p[i] = nullptr; } if (any) sync(); }
    ~Planes() { unmap(); }
};
}  // namespace

Camera3Stabilizer::Camera3Stabilizer(int id) : mId(id), mIon(open("/dev/ion", O_RDONLY | O_CLOEXEC)) {
    mCallbacks.process_capture_result = onResult; mCallbacks.notify = onNotify; mCallbacks.self = this;
    mWorker = std::thread(&Camera3Stabilizer::work, this); for (auto &t : mHelpers) t = std::thread(&Camera3Stabilizer::help, this);
}

Camera3Stabilizer::~Camera3Stabilizer() {
    drain(); report();
    { std::lock_guard<std::mutex> l(mLock); mStop = true; } mWake.notify_all(); mWorker.join();
    { std::lock_guard<std::mutex> l(mHelpLock); mHelpStop = true; } mHelpWake.notify_all(); for (auto &t : mHelpers) t.join();
    for (auto *m : mDefaults) if (m) free_camera_metadata(m);
    if (mIon >= 0) close(mIon);
}

const camera3_callback_ops_t *Camera3Stabilizer::wrapCallbacks(const camera3_callback_ops_t *ops) { mFramework = ops; return &mCallbacks; }

void Camera3Stabilizer::restart() { mEstimator.reset(); mSmoother.reset(); }

void Camera3Stabilizer::report() {
    if (mFrames) ALOGI("camera %d: %ld frames, %.1f ms each (open %.1f, copy %.1f, measure %.1f, draw %.1f), longest %.1f ms, %ld not possible, %ld not measured", mId, mFrames, mTime / mFrames, mStep[0] / mFrames, mStep[1] / mFrames, mStep[2] / mFrames, mStep[3] / mFrames, mWorst, mFailed, mMissed);
    mFrames = mFailed = mMissed = 0; mTime = mWorst = 0; for (double &d : mStep) d = 0;
}

void Camera3Stabilizer::configured(camera3_stream_configuration_t *list) {
    drain(); std::lock_guard<std::mutex> l(mLock); mStream = nullptr; restart();
    report();
    if (list->operation_mode == CAMERA3_STREAM_CONFIGURATION_CONSTRAINED_HIGH_SPEED_MODE) return;
    for (uint32_t i = 0; mIon >= 0 && i < list->num_streams; i++) {
        camera3_stream_t *s = list->streams[i];
        if (s->stream_type != CAMERA3_STREAM_OUTPUT || !(s->usage & GRALLOC_USAGE_HW_VIDEO_ENCODER) || s->width > kMaxWidth || s->height > kMaxHeight || s->width < 640) continue;
        // cached memory, else reading is very slow. The driver's own flags (old numbering) have to go: mixed with them (0x77) the allocator does not see "often"
        s->usage = (s->usage & ~(decltype(s->usage))(GRALLOC_USAGE_SW_READ_MASK | GRALLOC_USAGE_SW_WRITE_MASK)) | GRALLOC_USAGE_SW_READ_OFTEN | GRALLOC_USAGE_SW_WRITE_OFTEN;
        mStream = s; ALOGI("camera %d: video stream %ux%u format %#x, usage %#llx", mId, s->width, s->height, s->format, (unsigned long long)s->usage); break;
    }
}

void Camera3Stabilizer::request(const camera3_capture_request_t *r) {
    camera_metadata_ro_entry_t e;
    if (!r || !r->settings || find_camera_metadata_ro_entry(r->settings, ANDROID_CONTROL_VIDEO_STABILIZATION_MODE, &e) || !e.count) return;
    bool on = e.data.u8[0] != ANDROID_CONTROL_VIDEO_STABILIZATION_MODE_OFF;
    // a frame takes about 20 ms: too slow for 60 frames a second and slow motion
    if (!find_camera_metadata_ro_entry(r->settings, ANDROID_CONTROL_AE_TARGET_FPS_RANGE, &e) && e.count == 2 && e.data.i32[1] > 30) on = false;
    std::lock_guard<std::mutex> l(mLock); mOn = on;
}

void Camera3Stabilizer::drain() { std::unique_lock<std::mutex> l(mLock); mIdle.wait(l, [this] { return mJobs.empty() && !mBusy; }); }

void Camera3Stabilizer::onNotify(const camera3_callback_ops_t *ops, const camera3_notify_msg_t *msg) {
    const camera3_callback_ops_t *f = static_cast<const Callbacks *>(ops)->self->mFramework; f->notify(f, msg);
}

void Camera3Stabilizer::onResult(const camera3_callback_ops_t *ops, const camera3_capture_result_t *r) { static_cast<const Callbacks *>(ops)->self->result(r); }

void Camera3Stabilizer::result(const camera3_capture_result_t *r) {
    camera3_capture_result_t rest = *r; std::vector<camera3_stream_buffer_t> others; bool taken = false;
    {
        std::lock_guard<std::mutex> l(mLock);
        if (mStream) for (uint32_t i = 0; i < r->num_output_buffers; i++) {
            const camera3_stream_buffer_t &b = r->output_buffers[i];
            // buffers of a stream have to come back in order, so once one is waiting the others queue up too
            if (b.stream == mStream && ((mOn && b.status == CAMERA3_BUFFER_STATUS_OK) || !mJobs.empty() || mBusy)) { mJobs.push_back({r->frame_number, b, mOn && b.status == CAMERA3_BUFFER_STATUS_OK}); taken = true; }
            else others.push_back(b);
        }
    }
    if (!taken) { mFramework->process_capture_result(mFramework, r); return; }
    mWake.notify_one();
    rest.num_output_buffers = others.size(); rest.output_buffers = others.empty() ? nullptr : others.data();
    if (rest.result || rest.input_buffer || !others.empty()) mFramework->process_capture_result(mFramework, &rest);
}

void Camera3Stabilizer::work() {
    setpriority(PRIO_PROCESS, 0, -4);
    for (;;) {
        Job j;
        { std::unique_lock<std::mutex> l(mLock); mWake.wait(l, [this] { return mStop || !mJobs.empty(); }); if (mJobs.empty()) return; j = mJobs.front(); mJobs.pop_front(); mBusy = true; }
        if (j.on) process(j.buffer); else restart();
        camera3_capture_result_t r; memset(&r, 0, sizeof(r)); r.frame_number = j.frame; r.num_output_buffers = 1; r.output_buffers = &j.buffer;
        mFramework->process_capture_result(mFramework, &r);
        { std::lock_guard<std::mutex> l(mLock); mBusy = false; if (mJobs.empty()) mIdle.notify_all(); }
    }
}

void Camera3Stabilizer::help() {
    setpriority(PRIO_PROCESS, 0, -4); std::unique_lock<std::mutex> l(mHelpLock);
    for (;;) { mHelpWake.wait(l, [this] { return mHelpStop || mNext < kParts; }); if (mHelpStop) return; drawParts(l); }
}

void Camera3Stabilizer::drawParts(std::unique_lock<std::mutex> &l) {
    while (mNext < kParts) { int i = mNext++; l.unlock(); mPart(i); l.lock(); if (++mDone == kParts) mHelpDone.notify_all(); }
}

void Camera3Stabilizer::process(const camera3_stream_buffer_t &b) {
    const_cast<camera3_stream_buffer_t &>(b).acquire_fence = -1;
    if (b.release_fence >= 0) {
        pollfd p = {b.release_fence, POLLIN, 0}; int n; do n = poll(&p, 1, 500); while (n < 0 && errno == EINTR);
        close(b.release_fence); const_cast<camera3_stream_buffer_t &>(b).release_fence = -1;
    }
    const double t0 = nowMs(); const int w = b.stream->width, h = b.stream->height & ~1; Planes f(mIon);
    if (!f.map(*b.buffer, w, h)) { if (!mFailed++) ALOGE("camera %d: buffer layout not known, no stabilization", mId); restart(); return; }
    const double t1 = nowMs();
    if (!mSmoother) mSmoother.reset(new PathSmoother((kZoom - 1) / 2 / kZoom * 0.9 * w, (kZoom - 1) / 2 / kZoom * 0.9 * h));
    const int s = f.stride; mCopy.resize(f.size[0] + f.size[1]); uint8_t *cy = mCopy.data(), *cc = cy + f.size[0];
    memcpy(cy, f.p[0], f.size[0]); memcpy(cc, f.p[1], f.size[1]);
    const double t2 = nowMs();
    const Motion c = mSmoother->next(mEstimator.next(cy, w, h, s)); if (!mEstimator.ok()) mMissed++;
    const double t3 = nowMs();
    {
        std::unique_lock<std::mutex> l(mHelpLock); mPart = [&](int i) { warpRows(cy, cc, s, f.p[0], f.p[1], s, w, h, c, kZoom, (h * i / kParts) & ~1, (h * (i + 1) / kParts) & ~1); };
        mNext = mDone = 0; mHelpWake.notify_all(); drawParts(l); mHelpDone.wait(l, [this] { return mDone == kParts; });
    }
    const double t4 = nowMs(); f.unmap(); const double t5 = nowMs(), t = t5 - t0;
    mFrames++; mTime += t; mWorst = std::max(mWorst, t); mStep[0] += t1 - t0; mStep[1] += t2 - t1; mStep[2] += t3 - t2; mStep[3] += t4 - t3;
}

// ---- what the framework is told -----------------------------------------------------------------------------------------

static camera_metadata_t *withEntry(const camera_metadata_t *m, uint32_t tag, const uint8_t *v, size_t n) {
    camera_metadata_t *c = allocate_camera_metadata(get_camera_metadata_entry_count(m) + 4, get_camera_metadata_data_count(m) + 64);
    if (!c || append_camera_metadata(c, m)) { if (c) free_camera_metadata(c); return nullptr; }
    camera_metadata_entry_t e; int r = find_camera_metadata_entry(c, tag, &e) ? add_camera_metadata_entry(c, tag, v, n) : update_camera_metadata_entry(c, e.index, v, n, nullptr);
    if (r) { free_camera_metadata(c); return nullptr; }
    sort_camera_metadata(c); return c;
}

const camera_metadata_t *Camera3Stabilizer::extendInfo(int id, const camera_metadata_t *info) {
    static std::mutex lock; static camera_metadata_t *copies[8] = {}; std::lock_guard<std::mutex> l(lock);
    if (!info || id < 0 || id >= 8) return info;
    if (!copies[id]) { const uint8_t v[2] = {ANDROID_CONTROL_VIDEO_STABILIZATION_MODE_OFF, ANDROID_CONTROL_VIDEO_STABILIZATION_MODE_ON}; copies[id] = withEntry(info, ANDROID_CONTROL_AVAILABLE_VIDEO_STABILIZATION_MODES, v, 2); }
    return copies[id] ? copies[id] : info;
}

const camera_metadata_t *Camera3Stabilizer::defaultSettings(int type, const camera_metadata_t *s) {
    if (!s || type != CAMERA3_TEMPLATE_VIDEO_RECORD) return s;
    if (!mDefaults[type]) { const uint8_t v = ANDROID_CONTROL_VIDEO_STABILIZATION_MODE_ON; mDefaults[type] = withEntry(s, ANDROID_CONTROL_VIDEO_STABILIZATION_MODE, &v, 1); }
    return mDefaults[type] ? mDefaults[type] : s;
}
