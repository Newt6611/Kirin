#pragma once

#include "Core/Layer.hpp"

#include <memory>
#include <vector>

namespace kirin {

class LayerStack {
  public:
    ~LayerStack();
    void Push(std::unique_ptr<Layer> layer);
    std::vector<std::unique_ptr<Layer>>& Layers();

  private:
    std::vector<std::unique_ptr<Layer>> layers_;
};

} // namespace kirin
