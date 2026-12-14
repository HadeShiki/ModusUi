#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace modusui {

enum DirtyFlags : std::uint8_t {
    DirtyNone = 0,
    DirtyStyle = 1 << 0,
    DirtyLayout = 1 << 1,
    DirtyPaint = 1 << 2,
    DirtyText = 1 << 3,
    DirtyChildren = 1 << 4,
    DirtyVisibility = 1 << 5,
    DirtyAll = 0xFF
};

class Object {
public:
    Object() = default;
    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
    virtual ~Object() = default;

    virtual const char* ClassName() const { return "Object"; }

    const std::string& Name() const { return NameValue; }
    void SetName(std::string name) {
        NameValue = std::move(name);
        MarkDirty(DirtyPaint);
    }

    Object* Parent() { return ParentObject; }
    const Object* Parent() const { return ParentObject; }
    const std::vector<std::unique_ptr<Object>>& Children() const { return ChildList; }
    std::vector<std::unique_ptr<Object>>& MutableChildren() { return ChildList; }

    Object& AddChild(std::unique_ptr<Object> child);
    bool RemoveChild(Object* child);

    void MarkDirty(std::uint8_t flags);
    bool IsDirty(std::uint8_t flags) const { return (DirtyValue & flags) == flags && flags != 0; }
    std::uint8_t Dirty() const { return DirtyValue; }
    void ClearDirty(std::uint8_t flags) { DirtyValue = static_cast<std::uint8_t>(DirtyValue & ~flags); }
    void ClearAllDirty() { DirtyValue = DirtyNone; }

    void Walk(const std::function<void(Object&)>& fn);
    bool IsVisible() const { return VisibleFlag; }
    void SetVisible(bool visible, bool propagateLayout = true);
    bool IsEnabled() const { return EnabledFlag; }
    void SetEnabled(bool enabled);

protected:
    void SetParentInternal(Object* parent) { ParentObject = parent; }

private:
    std::string NameValue;
    Object* ParentObject = nullptr;
    std::vector<std::unique_ptr<Object>> ChildList;
    std::uint8_t DirtyValue = DirtyAll;
    bool VisibleFlag = true;
    bool EnabledFlag = true;
};

} // namespace modusui
