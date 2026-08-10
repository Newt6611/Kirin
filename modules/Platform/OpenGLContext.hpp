#pragma once

#include <cstdint>

namespace kirin {

class OpenGLContext {
  public:
    virtual ~OpenGLContext() = default;

    virtual void MakeCurrent() = 0;
    virtual void SwapBuffers() = 0;
    virtual void* FunctionLoader() const = 0;
    virtual std::uint32_t Width() const = 0;
    virtual std::uint32_t Height() const = 0;
};

} // namespace kirin
