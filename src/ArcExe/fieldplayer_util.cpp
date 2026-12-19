// fieldplayer_util.cpp - the object factory's prototype map.
//
// The file name is a leftover from matching; the file holds the prototype
// map, not field-player helpers.

#include "Common.h"
#include "Object.h"

// A function-local static, so the map is built the first time any
// registrar asks for it, whatever the order of the static initialisers.
CPrototypeMap* GetPrototypeMap()
{
    static CPrototypeMap s_prototypes;
    return &s_prototypes;
}

// Enter one prototype under its RTTI class name ("class CView", ...).
// A second prototype of the same class is ignored, and so is leaked.
void CPrototypeMap::Register(CObject* prototype)
{
    if (find(typeid(*prototype).name()) == end())
    {
        (*this)[typeid(*prototype).name()] = prototype;
    }
}

void CPrototypeMap::DeleteAll()
{
    iterator it = begin();
    while (it != end())
    {
        delete (*it).second;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family leaves the map value uncleared.
        (*it).second = 0;
#endif
        it++;
    }
    erase(begin(), end());
}
