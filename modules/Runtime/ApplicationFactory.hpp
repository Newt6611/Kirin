#pragma once

#include "Runtime/Application.hpp"

#include <memory>

namespace kirin {

std::unique_ptr<Application> CreateApplication();

} // namespace kirin
