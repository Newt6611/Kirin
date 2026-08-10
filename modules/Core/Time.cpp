#include "Core/Time.hpp"

namespace kirin {

Time::Time() : previous_(Clock::now()) {
}

double Time::Tick() {
    const Clock::time_point current = Clock::now();
    const std::chrono::duration<double> elapsed = current - previous_;
    previous_ = current;
    return elapsed.count();
}

} // namespace kirin
