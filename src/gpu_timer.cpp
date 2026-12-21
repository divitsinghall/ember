#include "gpu_timer.h"

GpuTimer::GpuTimer()
{
    glGenQueries(GpuPassCount, m_queries[0]);
    glGenQueries(GpuPassCount, m_queries[1]);
}

GpuTimer::~GpuTimer()
{
    glDeleteQueries(GpuPassCount, m_queries[0]);
    glDeleteQueries(GpuPassCount, m_queries[1]);
}

void GpuTimer::begin(GpuPass pass)
{
    glBeginQuery(GL_TIME_ELAPSED, m_queries[m_writeSet][pass]);
    m_started[m_writeSet][pass] = true;
}

void GpuTimer::end()
{
    glEndQuery(GL_TIME_ELAPSED);
}

bool GpuTimer::endFrame()
{
    bool allFresh = true;
    int readSet = 1 - m_writeSet;
    for (int pass = 0; pass < GpuPassCount; ++pass) {
        // Asking for the result of a query that never began is a GL error.
        if (!m_started[readSet][pass]) {
            m_milliseconds[pass] = 0.0f;
            continue;
        }

        GLuint query = m_queries[readSet][pass];
        GLint available = 0;
        glGetQueryObjectiv(query, GL_QUERY_RESULT_AVAILABLE, &available);
        if (available) {
            GLuint64 nanoseconds = 0;
            glGetQueryObjectui64v(query, GL_QUERY_RESULT, &nanoseconds);
            m_milliseconds[pass] = static_cast<float>(static_cast<double>(nanoseconds) / 1.0e6);
        } else {
            allFresh = false;
        }
        m_started[readSet][pass] = false;
    }
    m_writeSet = readSet;
    return allFresh;
}

float GpuTimer::milliseconds(GpuPass pass) const
{
    return m_milliseconds[pass];
}
