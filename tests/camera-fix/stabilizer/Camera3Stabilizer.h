/*
 * Runs VideoStabilizer on the frames a camera sends to the video encoder. Sits between the camera
 * driver and the framework: takes the encoder's buffers out of the results, draws them anew on a
 * thread of its own and hands them on in the same order. Everything else passes straight through.
 */
#pragma once
#include <hardware/camera3.h>
#include <system/camera_metadata.h>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "VideoStabilizer.h"

class Camera3Stabilizer {
public:
    explicit Camera3Stabilizer(int id);
    ~Camera3Stabilizer();

    const camera3_callback_ops_t *wrapCallbacks(const camera3_callback_ops_t *ops);
    void configured(camera3_stream_configuration_t *list);  // after the driver has accepted the streams
    void request(const camera3_capture_request_t *request);
    void drain();                                           // returns when no buffer is held back

    // what the framework is told: videoStabilizationMode ON exists and is the default for recording
    static const camera_metadata_t *extendInfo(int id, const camera_metadata_t *info);
    const camera_metadata_t *defaultSettings(int type, const camera_metadata_t *settings);

private:
    struct Callbacks : camera3_callback_ops_t { Camera3Stabilizer *self; };
    struct Job { uint32_t frame; camera3_stream_buffer_t buffer; bool on; };
    static void onResult(const camera3_callback_ops_t *ops, const camera3_capture_result_t *result);
    static void onNotify(const camera3_callback_ops_t *ops, const camera3_notify_msg_t *msg);
    void result(const camera3_capture_result_t *result);
    void work();
    void help();
    void process(const camera3_stream_buffer_t &buffer);
    void restart(); void report();

    const int mId; int mIon;
    Callbacks mCallbacks; const camera3_callback_ops_t *mFramework = nullptr;
    std::mutex mLock; std::condition_variable mWake, mIdle; std::deque<Job> mJobs; bool mBusy = false, mStop = false, mOn = false;
    camera3_stream_t *mStream = nullptr;
    MotionEstimator mEstimator; std::unique_ptr<PathSmoother> mSmoother; std::vector<uint8_t> mCopy;
    // threads that help with drawing: each part of a frame is done by whoever is free
    static const int kParts = 8, kHelpers = 3;
    void drawParts(std::unique_lock<std::mutex> &l);
    std::mutex mHelpLock; std::condition_variable mHelpWake, mHelpDone; int mNext = kParts, mDone = kParts; bool mHelpStop = false; std::function<void(int)> mPart;
    std::thread mWorker, mHelpers[kHelpers]; camera_metadata_t *mDefaults[CAMERA3_TEMPLATE_COUNT] = {};
    long mFrames = 0, mFailed = 0, mMissed = 0; double mTime = 0, mWorst = 0, mStep[4] = {};
};
