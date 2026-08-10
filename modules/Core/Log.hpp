#pragma once

#include <iosfwd>
#include <string_view>

namespace kirin {

enum class LogLevel { Trace, Info, Warning, Error };

class Log {
  public:
    explicit Log(std::ostream& output);
    void Write(LogLevel level, std::string_view message) const;

  private:
    std::ostream* output_;
};

} // namespace kirin

