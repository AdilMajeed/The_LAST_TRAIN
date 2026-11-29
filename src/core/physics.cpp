#include "physics.h"
#include "switches.h"
#include "util.h"

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{    
    outConnType = CONN_NONE;
    if (fromF < 1 || fromF > NUM_FLOORS)
        return false;
    if (toF < 1 || toF > NUM_FLOORS)
        return false;
    if (fromR < 1 || fromR > ROOMS_PER_FLOOR)
        return false;
    if (toR < 1 || toR > ROOMS_PER_FLOOR)
        return false;

    if (fromF == toF && fromR == toR)
        return false;

    if (fromF == toF)
    {
        int distance = fromR - toR;
        if (distance < 0)
            distance = -distance;

        if (distance != 1)
            return false;

        int leftRoom = fromR;
        if (toR < leftRoom)
            leftRoom = toR;

        char link = horizontalConn[fromF - 1][leftRoom - 1];

        if (link == CONN_SOLID_WALL)
            return false;
        if (link == CONN_NONE)
            return false;
        if (link == '1')
            return false;

        outConnType = link;
        return true;
    }

    if (fromR == 1 && toR == 1)
    {
        int a = fromF;
        int b = toF;
        bool okStairs = false;

        if ((a == 1 && b == 2) || (a == 2 && b == 1))
            okStairs = true;
        if ((a == 2 && b == 3) || (a == 3 && b == 2))
            okStairs = true;
        if ((a == 4 && b == 5) || (a == 5 && b == 4))
            okStairs = true;

        if (okStairs)
        {
            outConnType = 'S';
            return true;
        }
    }

    bool startL1 = false;
    bool endL1 = false;
    if ((fromF == 1 || fromF == 2) && (fromR == 2 || fromR == 3))
        startL1 = true;
    if ((toF == 1 || toF == 2) && (toR == 2 || toR == 3))
        endL1 = true;
    if (startL1 && endL1)
    {
        outConnType = '1';
        return true;
    }

    bool startL2 = false;
    bool endL2 = false;
    if (fromR == 4 && (fromF == 2 || fromF == 4 || fromF == 5))
        startL2 = true;
    if (toR == 4 && (toF == 2 || toF == 4 || toF == 5))
        endL2 = true;
    if (startL2 && endL2)
    {
        outConnType = '2';
        return true;
    }

    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor < 1 || targetFloor > NUM_FLOORS)
        return false;
    if (targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
        return false;

    if (connType == CONN_LOCKED_DOOR)
        return unlockFloor3Door(inventory, inventoryCount);

    if (connType == '2')
    {
        if (lift2Operational)
            return true;
        if (emergencyTripsLeft > 0)
            return true;
        return false;
    }

    if (connType == CONN_DOOR)
        return true;
    if (connType == CONN_WINDOW)
        return true;
    if (connType == 'S')
        return true;
    if (connType == '1')
        return true;

    return false;
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime)
{
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore)
{
    score = score + deltaScore;
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
            return true;
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        return false;
    inventory[inventoryCount] = itemSymbol;
    inventoryCount = inventoryCount + 1;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    int spot = -1;
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            spot = i;
            break;
        }
    }
    if (spot == -1)
        return false;

    for (int i = spot; i < inventoryCount - 1; i++)
        inventory[i] = inventory[i + 1];

    inventoryCount = inventoryCount - 1;
    inventory[inventoryCount] = '\0';
    return true;
}

