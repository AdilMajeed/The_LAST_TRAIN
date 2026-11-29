#include "switches.h"
#include "util.h"
#include "physics.h"

// Door lock mechanics, lifts, and cabinet verification without structures

bool canUseLift1(int fromFloor, int toFloor){
return (fromFloor == 0 || fromFloor == 1) &&(toFloor == 0 || toFloor == 1) &&(fromFloor != toFloor);
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft){
    if ((fromFloor != 1 && fromFloor != 3 && fromFloor != 4) ||(toFloor != 1 && toFloor != 3 && toFloor != 4) ||(fromFloor == toFloor)){
        return false;
    }

    if (lift2Operational){
        return true;
    }

    return emergencyTripsLeft > 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount){
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES], int& score){
    if (objectives[OBJ_FUSE_INSTALLED]){
        return false;
    }

    if (!hasItem(inventory, inventoryCount, ENT_FUSE)){
        return false;
    }

    if (!removeItem(inventory, inventoryCount, ENT_FUSE)){
        return false;
}
objectives[OBJ_FUSE_INSTALLED] = true;
applyScoreDelta(score, SCORE_INSTALL_FUSE);
return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]){
 if (enteredCode == nullptr){
        return false;
    }
 if (!objectives[OBJ_CLUE_4] ||!objectives[OBJ_CLUE_2] ||!objectives[OBJ_CLUE_7]){
        return false;
    }
 return stringEquals(enteredCode, "427");
}
