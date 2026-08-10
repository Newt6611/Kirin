#pragma once

#include <string_view>

namespace kirin {

class AudioDevice {
  public:
    virtual ~AudioDevice() = default;
    virtual void Update() = 0;
    virtual std::string_view DeviceName() const = 0;
};

} // namespace kirin
