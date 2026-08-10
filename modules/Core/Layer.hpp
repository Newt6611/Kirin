#pragma once

#include "Events/Event.hpp"

#include <string>

namespace kirin {

class Layer {
  public:
    explicit Layer(std::string name) : name_(std::move(name)) {
    }
    virtual ~Layer() = default;
    virtual void OnAttach() {
    }
    virtual void OnDetach() {
    }
    virtual void OnUpdate(double /*deltaSeconds*/) {
    }
    virtual void OnEvent(const Event& /*event*/) {
    }
    const std::string& Name() const {
        return name_;
    }

  private:
    std::string name_;
};

} // namespace kirin
