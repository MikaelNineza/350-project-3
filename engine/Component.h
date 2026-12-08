#pragma once

namespace ECSEngine {

/// Storage for every component of one type T, owned by an EntityManager.
///
/// Components are plain structs stored BY VALUE in a contiguous vector. Slot
/// indices are not EntityIDs, and slots are reused after a component is
/// removed. Games normally use EntityManager::GetComponent<T>() instead.
///
/// Read-only for client code: only the EntityManager may modify these
/// vectors. References into mStorage are invalidated by
/// EntityManager::AddComponent<T>() (the vector may reallocate).
///
/// Requirements on T: it must be move-assignable and move-constructible.
template <typename T>
class ComponentStorage {
public:
    std::vector<T> mStorage;        ///< Component values, alive or dead.
    std::vector<bool> mValid;       ///< mValid[slot]: slot holds a live component.
    std::vector<size_t> mFreeList;  ///< Dead slots ready for reuse (LIFO).
};

}  // namespace ECSEngine
