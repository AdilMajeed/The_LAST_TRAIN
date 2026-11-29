#include "physics.h"
#include "switches.h"
#include "util.h"

<<<<<<< HEAD
// Connection types for vertical movement
static const char CONN_STAIRS = 'S';
static const char CONN_LIFT1 = '1';
static const char CONN_LIFT2 = '2';

// Maximum possible score
static const int MAX_SCORE =
    SCORE_KEY_COLLECT +
    3 * SCORE_CLUE_FOUND +
    SCORE_CABINET_UNLOCK +
    SCORE_TRAIN_KEY +
    SCORE_RESCUE_PASSENGER +
    SCORE_SECURE_CAT +
    SCORE_INSTALL_FUSE +
    SCORE_LIFT_PASS +
    SCORE_PREPARE_TRAIN +
    SCORE_MISSION_VICTORY;
=======
#include "physics.h"
#include "util.h"

static bool isLift2Stop(int floor, int room)
{
    if (room == 4 && (floor == 2 || floor == 4 || floor == 5))
    
        return true;
    
    else
        return false;
}

static bool isStairRoom(int floor, int room)
{
    if (room == 1 && floor >= 1 && floor <= NUM_FLOORS)
        return true;

    return false;
}
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{
    outConnType = CONN_NONE;

<<<<<<< HEAD
    // Validate floor and room numbers
=======
    // Check if the room numbers are valid
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    if (fromF < 1 || fromF > NUM_FLOORS ||
        toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR ||
        toR < 1 || toR > ROOMS_PER_FLOOR)
    {
        return false;
    }

<<<<<<< HEAD
    // A room cannot connect to itself
    if (fromF == toF && fromR == toR)
    {
        return false;
    }

    // Check horizontal connections
    if (fromF == toF)
    {
        if (horizontalConn == nullptr)
        {
            return false;
        }

        int connectionIndex;

        if (toR == fromR + 1)
        {
            connectionIndex = fromR - 1;
        }
        else if (toR == fromR - 1)
        {
            connectionIndex = toR - 1;
        }
        else
        {
            return false;
        }

        outConnType = horizontalConn[fromF - 1][connectionIndex];

        if (outConnType == CONN_NONE ||
            outConnType == CONN_SOLID_WALL)
        {
            outConnType = CONN_NONE;
            return false;
        }

        return true;
    }

    // Check stairs
    if ((fromF == 1 && fromR == 1 && toF == 2 && toR == 1) ||
        (fromF == 2 && fromR == 1 && toF == 1 && toR == 1) ||
        (fromF == 2 && fromR == 1 && toF == 3 && toR == 1) ||
        (fromF == 3 && fromR == 1 && toF == 2 && toR == 1) ||
        (fromF == 4 && fromR == 1 && toF == 5 && toR == 1) ||
        (fromF == 5 && fromR == 1 && toF == 4 && toR == 1))
    {
        outConnType = CONN_STAIRS;
        return true;
    }

    // Check Lift 1
    if ((fromF == 1 && fromR == 3 && toF == 2 && toR == 3) ||
        (fromF == 2 && fromR == 3 && toF == 1 && toR == 3))
    {
        outConnType = CONN_LIFT1;
        return true;
    }

    // Check Lift 2
    if ((fromF == 2 && fromR == 4 && toF == 4 && toR == 4) ||
        (fromF == 4 && fromR == 4 && toF == 2 && toR == 4) ||
        (fromF == 4 && fromR == 4 && toF == 5 && toR == 4) ||
        (fromF == 5 && fromR == 4 && toF == 4 && toR == 4))
=======
    if (fromF == toF && fromR == toR)
        return false;

    if (fromF == toF)
    {
        if (fromR - toR == 1 || toR - fromR == 1)
        {
            int connectionIndex;

            if (fromR < toR)
                connectionIndex = fromR - 1;
            else
                connectionIndex = toR - 1;

            char connection = horizontalConn[fromF - 1][connectionIndex];

            if (connection == CONN_DOOR ||
                connection == CONN_WINDOW ||
                connection == CONN_LOCKED_DOOR)
            {
                outConnType = connection;
                return true;
            }

            if (connection == CONN_SOLID_WALL)
            {
                outConnType = CONN_SOLID_WALL;
                return false;
            }
        }

        return false;
    }

    if (isStairRoom(fromF, fromR) && isStairRoom(toF, toR))
    {
        int lowerFloor;
        int floorGap;

        if (fromF < toF)
            lowerFloor = fromF;
        else
            lowerFloor = toF;

        if (fromF > toF)
            floorGap = fromF - toF;
        else
            floorGap = toF - fromF;

      
        if (floorGap == 1 && lowerFloor != 3)
        {
            outConnType = CONN_STAIRS;
            return true;
        }
    }

    if ((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1))
    {
        if ((fromR == 2 || fromR == 3) &&
            (toR == 2 || toR == 3))
        {
            outConnType = CONN_LIFT1;
            return true;
        }
    }

    if (isLift2Stop(fromF, fromR) && isLift2Stop(toF, toR))
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    {
        outConnType = CONN_LIFT2;
        return true;
    }

    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY],
                 int inventoryCount,
                 int emergencyTripsLeft,
                 bool lift2Operational)
{
<<<<<<< HEAD
    // Validate destination
=======
    
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

<<<<<<< HEAD
    // Validate inventory
    if (inventory == nullptr ||
        inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    // Ordinary door
    if (connType == CONN_DOOR)
=======
    
    if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY)
        return false;
    if (connType == CONN_DOOR ||
        connType == CONN_WINDOW ||
        connType == CONN_STAIRS)
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    {
        return true;
    }

<<<<<<< HEAD
    // Window
    if (connType == CONN_WINDOW)
    {
        return true;
    }

    // Locked door requires Master Key
    if (connType == CONN_LOCKED_DOOR)
    {
        return unlockFloor3Door(inventory, inventoryCount);
    }

    // Stairs
    if (connType == CONN_STAIRS)
    {
        return true;
    }

    // Lift 1 connects floors 1 and 2 at room 3
    if (connType == CONN_LIFT1)
    {
        if (targetRoom != 3)
        {
            return false;
        }

        if (targetFloor == 1)
        {
            return canUseLift1(1, 2);
        }

        if (targetFloor == 2)
        {
            return canUseLift1(2, 1);
        }
=======
    if (connType == CONN_LOCKED_DOOR)
    {
        if (hasItem(inventory, inventoryCount, ENT_MASTER_KEY))
            return true;
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc

        return false;
    }

<<<<<<< HEAD
    // Lift 2 connects floors 2, 4 and 5 at room 4
    if (connType == CONN_LIFT2)
    {
        if (targetRoom != 4)
        {
            return false;
        }

        if (targetFloor == 2)
        {
            return canUseLift2(2, 4, lift2Operational,
                               emergencyTripsLeft);
        }

        if (targetFloor == 4)
        {
            return canUseLift2(4, 2, lift2Operational,
                               emergencyTripsLeft);
        }

        if (targetFloor == 5)
        {
            return canUseLift2(5, 2, lift2Operational,
                               emergencyTripsLeft);
=======
    if (connType == CONN_LIFT1)
        return true;

    
    if (connType == CONN_LIFT2)
    {
        if (!isLift2Stop(targetFloor, targetRoom))
            return false;

    
        if (lift2Operational)
        {
            if (hasItem(inventory, inventoryCount, ENT_LIFT_PASS))
                return true;

            return false;
        }

        if (emergencyTripsLeft > 0 &&
            hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD))
        {
            return true;
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
        }

        return false;
    }

<<<<<<< HEAD
    // Unknown connection type
=======
    return false;
}


bool isEmergencyLift2Trip(char connType, bool lift2Operational)
{
    if (connType == CONN_LIFT2 && !lift2Operational)
        return true;

>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    return false;
}


void applyResourceDelta(int& energy, int& time,
                        int deltaEnergy, int deltaTime)
{
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
<<<<<<< HEAD

=======
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}


<<<<<<< HEAD

void applyScoreDelta(int& score, int deltaScore)
{
    score = clampInt(score + deltaScore, 0, MAX_SCORE);
}

=======
void applyScoreDelta(int& score, int deltaScore)
{
    score = score + deltaScore;

    if (score < 0)
        score = 0;
}
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc


bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY],
             int inventoryCount, char itemSymbol)
{
<<<<<<< HEAD
    if (inventory == nullptr)
    {
        return false;
    }

    if (inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    if (itemSymbol == ENT_NONE)
=======
    if (inventory == nullptr ||
        inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY ||
        itemSymbol == ENT_NONE)
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    {
        return false;
    }

    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
<<<<<<< HEAD
        {
            return true;
        }
=======
            return true;
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    }

    return false;
}
<<<<<<< HEAD
bool addItem(char inventory[MAX_INVENTORY_CAPACITY],
             int& inventoryCount, char itemSymbol)
{
    if (inventory == nullptr)
    {
        return false;
    }

    if (inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    if (itemSymbol == ENT_NONE)
    {
        return false;
    }

    // Check whether inventory is full
    if (inventoryCount == MAX_INVENTORY_CAPACITY)
=======


bool addItem(char inventory[MAX_INVENTORY_CAPACITY],
             int& inventoryCount, char itemSymbol)
{
    if (inventory == nullptr ||
        inventoryCount < 0 ||
        inventoryCount >= MAX_INVENTORY_CAPACITY ||
        itemSymbol == ENT_NONE)
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    {
        return false;
    }

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;

    return true;
}

<<<<<<< HEAD
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY],
                int& inventoryCount, char itemSymbol)
{
    if (inventory == nullptr)
=======

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY],
                int& inventoryCount, char itemSymbol)
{
    if (inventory == nullptr ||
        inventoryCount <= 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY ||
        itemSymbol == ENT_NONE)
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    {
        return false;
    }

<<<<<<< HEAD
    if (inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    if (itemSymbol == ENT_NONE)
    {
        return false;
    }

    // Find the item
    int itemPosition = -1;
=======
    int foundIndex = -1;
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc

    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
<<<<<<< HEAD
            itemPosition = i;
=======
            foundIndex = i;
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
            break;
        }
    }

<<<<<<< HEAD
    // Item was not found
    if (itemPosition == -1)
    {
        return false;
    }

    // Shift remaining items one position to the left
    for (int i = itemPosition; i < inventoryCount - 1; i++)
=======

    if (foundIndex == -1)
        return false;

    // Move the remaining items one position to the left
    for (int i = foundIndex; i < inventoryCount - 1; i++)
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    {
        inventory[i] = inventory[i + 1];
    }

<<<<<<< HEAD
    // Reduce inventory count
    inventoryCount--;

    // Clear the unused position
=======
    inventoryCount--;
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
    inventory[inventoryCount] = ENT_NONE;

    return true;
}
<<<<<<< HEAD
=======



// Movement validation and resource adjustments without structures
>>>>>>> 779e4b8983b195b4262fff8749e8e9cb60b5bdcc
