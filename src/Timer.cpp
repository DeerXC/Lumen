#include "Timer.h"

Timer::Timer()
    : m_previous(std::chrono::steady_clock::now())
{
}

float Timer::Tick()
{
    const auto now = std::chrono::steady_clock::now();
    const float dt = std::chrono::duration<float>(now - m_previous).count();
    m_previous = now;
    return dt;
}
