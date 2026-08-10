#include "Core/Log.hpp"

#include <ostream>

namespace kirin {
namespace {
constexpr std::string_view Label(LogLevel level) {
    switch (level) {
    case LogLevel::Trace: return "trace";
    case LogLevel::Info: return "info";
    case LogLevel::Warning: return "warning";
    case LogLevel::Error: return "error";
    }
    return "unknown";
}
} // namespace

Log::Log(std::ostream& output) : output_(&output) {
}

void Log::Write(LogLevel level, std::string_view message) const {
    *output_ << '[' << Label(level) << "] " << message << '\n';
}

} // namespace kirin
