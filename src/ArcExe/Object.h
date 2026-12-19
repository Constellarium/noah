// Object.h - CObject, the factory registrar and the two class maps.
//
// Every scriptable or swappable class of the engine derives from CObject.
// A class registers itself by defining one static "registrar" instance,
// built with a special constructor that takes an empty tag argument:
//
//   1. The registrar constructor builds the static instance (base and
//      member constructors run, the vtable is set) but skips the normal
//      constructor body.
//   2. It then creates a real object with new and the normal constructor
//      and stores it in the prototype map, keyed by the RTTI name of the
//      class.
//   3. Classes with a script name also store "script name -> RTTI name"
//      in the name map.
//
// Later code creates objects by name: look the RTTI name up, find the
// prototype and call its virtual Create (slot 1).

#ifndef ARC_OBJECT_H
#define ARC_OBJECT_H

#include "Common.h"

// The one-byte tag that selects the registrar constructor. Its inline
// constructor returns this and does nothing else. It is passed by value,
// which is why the callers copy one byte.
class CRegistrar
{
public:
    CRegistrar() {}
};

// The constructor and destructor of CObject only set the vtable.
class CObject
{
public:
    // No constructor is declared. The compiler makes the implicit one
    // (it stores the vtable) only when a derived constructor needs it, so
    // it is emitted after the derived class's virtual functions. That is
    // the order in the original.
    // A declared CObject() {} is emitted right after CActor() instead.
    virtual ~CObject() {}
    // Slot 1: make a new object of the same class as this prototype.
    virtual CObject* Create() = 0;
};

// Prototype map: RTTI name -> prototype object.
class CPrototypeMap : public std::map<std::string, CObject*>
{
public:
    // The prototypes are deleted with the map, by the local static's
    // atexit destructor.
    ~CPrototypeMap() { DeleteAll(); }

    void Register(CObject* prototype);
    void DeleteAll();

    // A new object of the class with this RTTI
    // name, made by its prototype's Create (slot 1).
    CObject* Create(const std::string& typeName)
    {
        return (*this)[typeName]->Create();
    }

    // The same, keyed by a class's type_info (the scene manager's records
    // hold &typeid(...)). The keys are the decorated names: the original
    // calls type_info::raw_name, not name(), so the runtime's name
    // demangler is not linked in.
    CObject* Create(const type_info& type)
    {
        return (*this)[type.name()]->Create();
    }
};
CPrototypeMap* GetPrototypeMap();

class CActor;

// Name map: script name -> RTTI name.
class CNameMap : public std::map<std::string, std::string>
{
public:
    // Defined in Actor.h: create the actor
    // registered under a script name.
    CActor* CreateActor(std::string name);

    ~CNameMap();    // 0043322D, out of line in namemap.cpp

    // Defined in Actor.h after CActor: in c2dactor it follows CActor()
    // and its virtuals in the emitted order.
    void Register(std::string name, const type_info& type);
};
CNameMap* GetNameMap();

// DECLARE_FACTORY(cls) goes first in the class body, so that Create and
// IsKindOf take vtable slots 1 and 2. It declares:
//   - the registrar constructor (inline, so it is emitted after the
//     file's marker),
//   - Create, slot 1: new cls,
//   - IsKindOf, slot 2: compares a type_info with typeid(cls).
// Both are written the way the original code compiles at /Od: the
// registrar passes new cls straight to Register (no named local; the
// frame is one dword smaller with one), and IsKindOf uses if/return
// true/return false (je, mov al,1, jmp, xor al,al; a ?: or a plain
// return of the comparison gives setne instead).
// Base classes and members are built by their default constructors
// before the body runs; the class's own constructor body is skipped.
#define DECLARE_FACTORY(cls)                                   \
public:                                                        \
    cls(CRegistrar)                                            \
    {                                                          \
        GetPrototypeMap()->Register(new cls);                  \
    }                                                          \
    virtual CObject* Create() { return new cls; }              \
    virtual bool IsKindOf(const type_info& type)               \
    {                                                          \
        if (type == typeid(cls))                               \
            return true;                                       \
        return false;                                          \
    }

// Same, for classes that scripts create by name. The registrar takes the
// tag and the script name (by value, ret 0x14) and adds the name map
// entry after registering the prototype.
#define DECLARE_FACTORY_NAMED(cls)                             \
public:                                                        \
    cls(CRegistrar, std::string name)                          \
    {                                                          \
        GetPrototypeMap()->Register(new cls);                  \
        GetNameMap()->Register(name, typeid(cls));             \
    }                                                          \
    virtual CObject* Create() { return new cls; }              \
    virtual bool IsKindOf(const type_info& type)               \
    {                                                          \
        if (type == typeid(cls))                               \
            return true;                                       \
        return false;                                          \
    }

// IMPLEMENT_FACTORY defines the static registrar instance. Its
// initializer is the class's start-up entry.
#define IMPLEMENT_FACTORY(cls) \
    static cls s_registrar##cls((CRegistrar()));
#define IMPLEMENT_FACTORY_NAMED(cls, name) \
    static cls s_registrar##cls(CRegistrar(), std::string(name));

#endif // ARC_OBJECT_H
