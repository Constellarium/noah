// Actor.h - CActor, the base of everything placed in a scene: the
// player, villagers, enemies, effects.
//
// CActor has no data members. The position and the draw slot belong to
// the two subclasses, C2dActor and C3dActor, which both keep a CVector
// at +4 and put Draw in slot 6. Code that holds a CActor* and needs
// either one casts to the subclass.

#ifndef ARC_ACTOR_H
#define ARC_ACTOR_H

#include "Object.h"
// No Math3d.h here: CActor has no CVector. Actor2d.h and Actor3d.h
// include it after this file, so CVector() is defined after CActor and
// Register, which is the order the original emits them.

class CRC;

class CActor : public CObject
{
    DECLARE_FACTORY(CActor)     // slots 1 Create (00401B90), 2 IsKindOf (00401C00)
public:
    CActor() {}                 // inline COMDAT 00401B70
    // Declared, not implicit: the destructor stores the CActor vtable
    // before it calls ~CObject.
    virtual ~CActor() {}
    // Slot 3: called once right after the actor is created by name.
    virtual void Reset() {}
    // Slot 4: one tick. Returning false asks the owner to delete the actor.
    virtual bool Update() { return true; }
    // Slot 5: receive a message. CArcturusActor overrides it.
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c) {}
};

// The name map's create-by-name. It needs the full CActor for the
// dynamic_cast, which is why it lives here and not in Object.h.
// An unknown name is not checked: operator[] inserts an empty entry and
// the prototype lookup then fails.
inline CActor* CNameMap::CreateActor(std::string name)
{
    return dynamic_cast<CActor*>(GetPrototypeMap()->Create((*this)[name]));
}

// The name map's registration. Its body comes after CActor because the
// compiler emits a function's new inline callees in the order of their
// definitions: in c2dactor's registrar the original has CActor() and its
// virtuals first, then Register, then CVector().
inline void CNameMap::Register(std::string name, const type_info& type)
{
    (*this)[name] = type.name();
}

#endif // ARC_ACTOR_H
