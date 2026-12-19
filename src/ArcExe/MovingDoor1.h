// MovingDoor1.h - CMovingDoor1, the sliding jail door (script name "movingdoor1").

#ifndef ARC_MOVINGDOOR1_H
#define ARC_MOVINGDOOR1_H

#include "Arcturus3dActor.h"

class CMovingDoor1 : public CArcturus3dActor
{
    DECLARE_FACTORY_NAMED(CMovingDoor1)     // registrar 005FFD10
public:
    CMovingDoor1();                         // 005FFA5B
    virtual ~CMovingDoor1();                // 005FFA7A

    virtual void Reset();                   // slot 3, 005FFA96
    virtual bool Update();                  // slot 4, 005FFAB3
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
                                            // Slot 5
    virtual int  StateStep(int state);      // slot 7, 005FFBE0
};

#endif // ARC_MOVINGDOOR1_H
