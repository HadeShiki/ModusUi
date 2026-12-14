#pragma once

#include "../Object/BasicTypes.hpp"
#include "../Object/Object.hpp"

#include <functional>
#include <string>
#include <variant>
#include <vector>

namespace modusui {

enum class PropertyType { Bool, Int, Float, String, Color };

using PropertyValue = std::variant<bool, int, float, std::string, Color>;

struct Property {
    std::string Name;
    PropertyType Type = PropertyType::String;
    std::function<PropertyValue(const Object&)> Get;
    std::function<void(Object&, const PropertyValue&)> Set;
};

struct TypeInfo {
    std::string Name;
    const char* BaseName = "Object";
    std::vector<Property> Properties;
};

class TypeRegistry {
public:
    void Register(TypeInfo info) { Types.push_back(std::move(info)); }

    const TypeInfo* Find(const std::string& name) const {
        for (const auto& type : Types) {
            if (type.Name == name) {
                return &type;
            }
        }
        return nullptr;
    }

    const std::vector<TypeInfo>& All() const { return Types; }

private:
    std::vector<TypeInfo> Types;
};

} // namespace modusui
