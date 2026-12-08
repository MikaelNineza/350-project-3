#pragma once

#include <array>
#include <tuple>

namespace ECSEngine {

/// Handle to an entity: an index into one scene's EntityManager.
///
/// It is a plain number, not an owner. Copying it is cheap and does not keep
/// the entity alive. It is valid only:
///  - in the EntityManager (scene) that issued it, and
///  - until EntityManager::RemoveEntity(id) is called. After that the same
///    number may be handed out again for a new entity (see EntityManager.h).
/// Check EntityManager::ValidEntity(id) before using an id you stored earlier.
using EntityID = size_t;

/// The record the EntityManager keeps for each entity slot. An entity has no
/// data of its own beyond its id and a type name; all game data lives in
/// components.
///
/// Only the EntityManager can create Entity objects. Games see them only
/// while iterating an EntityManager (`for (const auto& e : em)`), and those
/// references are invalidated by EntityManager::CreateEntity().
class Entity {
public:
    /// The entity's id. Also returned for removed slots, so check
    /// EntityManager::ValidEntity(GetID()) while iterating.
    EntityID GetID() const { return mID; }
    /// The name given to EntityManager::CreateEntity(), returned as a copy.
    /// Some built-in systems rely on it: InputSystem and CombatSystem tell the
    /// players apart by the names "player1" and "player2".
    std::string GetType() const { return mType; }

private:
    Entity() = default;
    Entity(EntityID eid, const std::string& name) : mID(eid), mType(name) {}
    EntityID mID;
    std::string mType;

    template <typename... T>
    friend class EntityManager;
};

}  // namespace ECSEngine
