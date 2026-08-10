#pragma once

#include <chrono>

namespace kirin {

class Time {
  public:
    using Clock = std::chrono::steady_clock;
    Time();
    double Tick();

  private:
    Clock::time_point previous_;
};

} // namespace kirin
