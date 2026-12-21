#pragma once

#include <glad/glad.h>

// A plain enum so a pass can index the query arrays directly.
enum GpuPass {
    GpuPassShadow,
    GpuPassForward,
    GpuPassTonemap,
    GpuPassUi,
    GpuPassCount,
};

// Times each pass with GL_TIME_ELAPSED queries. Results are read one frame later, and only once
// the GPU has them, so the CPU never waits on the GPU.
class GpuTimer {
public:
    GpuTimer();
    ~GpuTimer();
    GpuTimer(const GpuTimer&) = delete;
    GpuTimer& operator=(const GpuTimer&) = delete;

    // Only one GL_TIME_ELAPSED query can be active at a time, so timed passes must not overlap.
    void begin(GpuPass pass);
    void end();
    // Call once per frame after the last timed pass. Returns false if a pass that ran last frame had
    // no result ready yet and so still shows an older value.
    bool endFrame();
    // A pass that was skipped last frame reads 0.
    float milliseconds(GpuPass pass) const;

private:
    // One set is written this frame while the other, written last frame, is read.
    GLuint m_queries[2][GpuPassCount] = {};
    bool m_started[2][GpuPassCount] = {};
    float m_milliseconds[GpuPassCount] = {};
    int m_writeSet = 0;
};
