#pragma once

#include <ctime>
#include "InfluxReporter.h"
#include "SystemMetrics.h"

// RAII frame timer. Measures wall-clock duration from construction to destruction
// using CLOCK_MONOTONIC, then asynchronously reports metrics to InfluxDB every
// reportIntervalFrames frames (default 30 ≈ 1 s at 30 fps).
//
// Usage:
//   while (running) {
//       FrameTimer timer(reporter);   // starts clock
//       // ... process frame ...
//   }                                 // destructor fires, conditionally reports
class FrameTimer {
public:
    explicit FrameTimer(InfluxReporter& reporter, int reportIntervalFrames = 30);
    ~FrameTimer();

    FrameTimer(const FrameTimer&)            = delete;
    FrameTimer& operator=(const FrameTimer&) = delete;

    double elapsedMs() const;

private:
    InfluxReporter&  reporter_;
    int              reportIntervalFrames_;
    struct timespec  startTime_;

    static int frameCount_;
};
