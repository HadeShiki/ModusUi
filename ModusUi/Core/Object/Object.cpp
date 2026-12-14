#include "Object.hpp"

namespace modusui {

Object& Object::AddChild(std::unique_ptr<Object> child) {
    child->ParentObject = this;
    Object& ref = *child;
    ChildList.push_back(std::move(child));
    MarkDirty(DirtyChildren | DirtyLayout | DirtyPaint);
    return ref;
}

bool Object::RemoveChild(Object* child) {
    for (auto it = ChildList.begin(); it != ChildList.end(); ++it) {
        if (it->get() == child) {
            ChildList.erase(it);
            MarkDirty(DirtyChildren | DirtyLayout | DirtyPaint);
            return true;
        }
    }
    return false;
}

void Object::MarkDirty(std::uint8_t flags) {
    DirtyValue = static_cast<std::uint8_t>(DirtyValue | flags);
    if (ParentObject == nullptr) {
        return;
    }
    std::uint8_t propagate = DirtyPaint;
    if (flags & (DirtyLayout | DirtyVisibility | DirtyChildren | DirtyText | DirtyStyle)) {
        propagate = static_cast<std::uint8_t>(propagate | DirtyLayout | DirtyChildren);
    }
    if (propagate != DirtyNone &&
        (ParentObject->DirtyValue & propagate) != propagate) {
        ParentObject->MarkDirty(propagate);
    }
}

void Object::Walk(const std::function<void(Object&)>& fn) {
    fn(*this);
    for (auto& child : ChildList) {
        child->Walk(fn);
    }
}

void Object::SetVisible(bool visible, bool propagateLayout) {
    if (VisibleFlag == visible) {
        return;
    }
    VisibleFlag = visible;
    MarkDirty(static_cast<std::uint8_t>(DirtyVisibility | DirtyPaint |
                                         (propagateLayout ? DirtyLayout : 0)));
}

void Object::SetEnabled(bool enabled) {
    if (EnabledFlag == enabled) {
        return;
    }
    EnabledFlag = enabled;
    MarkDirty(DirtyPaint);
}

} // namespace modusui
