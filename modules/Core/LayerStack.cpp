#include "Core/LayerStack.hpp"

#include <utility>

namespace kirin {

LayerStack::~LayerStack() {
    for (std::vector<std::unique_ptr<Layer>>::reverse_iterator iterator = layers_.rbegin();
         iterator != layers_.rend(); ++iterator) {
        (*iterator)->OnDetach();
    }
}

void LayerStack::Push(std::unique_ptr<Layer> layer) {
    layer->OnAttach();
    layers_.push_back(std::move(layer));
}

std::vector<std::unique_ptr<Layer>>& LayerStack::Layers() {
    return layers_;
}

} // namespace kirin
