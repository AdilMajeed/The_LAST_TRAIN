#include "switches.h"
#include "physics.h"
#include "util.h"

bool canUseLift1(int fromFloor, int toFloor)
{
    if (fromFloor != 1 && fromFloor != 2)
        return false;
    if (toFloor != 1 && toFloor != 2)
        return false;
    return true;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft)
{
    bool startOk = (fromFloor == 2 || fromFloor == 4 || fromFloor == 5);
    bool endOk = (toFloor == 2 || toFloor == 4 || toFloor == 5);
    if (!startOk || !endOk)
        return false;

    if (lift2Operational)
        return true;
    if (emergencyTripsLeft > 0)
        return true;
    return false;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score)
{
    if (!hasItem(inventory, inventoryCount, ENT_FUSE))
        return false;

    removeItem(inventory, inventoryCount, ENT_FUSE);
    objectives[OBJ_FUSE_INSTALLED] = true;

    if (objectives[OBJ_LIFT_PASS])
        objectives[OBJ_LIFT2_ACTIVE] = true;

    score = score + SCORE_INSTALL_FUSE;
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES])
{
    if (enteredCode == 0)
        return false;
    if (!stringEquals(enteredCode, "427"))
        return false;
    if (!objectives[OBJ_CLUE_4])
        return false;
    if (!objectives[OBJ_CLUE_2])
        return false;
    if (!objectives[OBJ_CLUE_7])
        return false;
    return true;
}

