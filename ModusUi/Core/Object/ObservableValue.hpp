#pragma once

#include <functional>
#include <utility>
#include <vector>

namespace modusui {

template <typename T>
class ObservableValue {
public:
    explicit ObservableValue(T initial = T{}) : Value(std::move(initial)) {}

    const T& Get() const { return Value; }
    operator const T&() const { return Value; }

    void Set(T next) {
        if (next == Value) {
            return;
        }
        Value = std::move(next);
        for (auto& listener : Listeners) {
            if (listener.Active) {
                listener.Callback(Value);
            }
        }
    }

    std::size_t Subscribe(std::function<void(const T&)> callback) {
        const std::size_t id = NextId++;
        Listeners.push_back({id, std::move(callback), true});
        return id;
    }

    void Unsubscribe(std::size_t id) {
        for (auto& listener : Listeners) {
            if (listener.Id == id) {
                listener.Active = false;
            }
        }
    }

private:
    struct Listener {
        std::size_t Id;
        std::function<void(const T&)> Callback;
        bool Active;
    };

    T Value;
    std::vector<Listener> Listeners;
    std::size_t NextId = 1;
};

} // namespace modusui
