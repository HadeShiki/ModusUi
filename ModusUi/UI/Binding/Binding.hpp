#pragma once

#include "../../Core/Object/ObservableValue.hpp"

#include <functional>
#include <utility>

namespace modusui::ui {

struct BindingHandle {
    std::function<void()> Disconnect;
    void Release() {
        if (Disconnect) {
            Disconnect();
            Disconnect = nullptr;
        }
    }
};

template <typename T>
BindingHandle BindOneWay(ObservableValue<T>& source, std::function<void(const T&)> setter) {
    BindingHandle handle;
    setter(source.Get());
    const std::size_t id = source.Subscribe([setter](const T& value) { setter(value); });
    handle.Disconnect = [&source, id]() { source.Unsubscribe(id); };
    return handle;
}

template <typename T>
BindingHandle BindTwoWay(ObservableValue<T>& source, std::function<T()> getter,
                         std::function<void(const T&)> setter,
                         std::function<void(std::function<void()>)> subscribeChanged) {
    BindingHandle handle;
    setter(source.Get());
    const std::size_t id = source.Subscribe([setter](const T& value) { setter(value); });
    subscribeChanged([&source, getter]() { source.Set(getter()); });
    handle.Disconnect = [&source, id]() { source.Unsubscribe(id); };
    return handle;
}

} // namespace modusui::ui
