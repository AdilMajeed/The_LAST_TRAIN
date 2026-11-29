#include "viewer_iface.h"
#include "level.h"
#include <iostream>

using namespace std;

static const char* checklistLabel[NUM_OBJECTIVES] = {
    "Master Key collected",
    "Clue 4 found",
    "Clue 2 found",
    "Clue 7 found",
    "Cabinet unlocked",
    "Train Key collected",
    "Fuse collected",
    "Fuse installed",
    "Lift Pass collected",
    "Lift 2 active",
    "Passenger rescued",
    "Cat Carrier collected",
    "Cat secured",
    "Train prepared",
    "Mission won",
    "Mission failed"
};

static void drawMeter(int value, int maximum)
{
    int filled = 0;
    if (maximum > 0)
        filled = (value * 10) / maximum;
    if (filled < 0)
        filled = 0;
    if (filled > 10)
        filled = 10;

    cout << "[";
    for (int i = 0; i < 10; i++)
    {
        if (i < filled)
            cout << "*";
        else
            cout << ".";
    }
    cout << "]";
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    cout << "======== PLAYER STATUS ========" << endl;
    cout << "You are at F" << playerFloor << "-R" << playerRoom << endl;

    cout << "Energy ";
    drawMeter(energy, MAX_ENERGY);
    cout << " " << energy << "/" << MAX_ENERGY << endl;

    cout << "Time   ";
    drawMeter(time, MAX_TIME);
    cout << " " << time << "/" << MAX_TIME << endl;

    cout << "Score  " << score << endl;
    cout << "Emergency trips: " << emergencyTripsLeft << endl;

    cout << "Bag: ";
    if (inventoryCount <= 0)
    {
        cout << "empty";
    }
    else
    {
        for (int i = 0; i < inventoryCount; i++)
        {
            cout << getEntityName(inventory[i]);
            if (i + 1 < inventoryCount)
                cout << " | ";
        }
    }
    cout << endl;
    cout << "===============================" << endl;
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    cout << "Room F" << floor << "-R" << room << " contents:" << endl;
    if (entityCount <= 0)
    {
        cout << "  (nothing left here)" << endl;
        return;
    }

    for (int i = 0; i < entityCount; i++)
    {
        char sym = roomEntities[floor - 1][room - 1][i];
        cout << "  " << sym << " = " << getEntityName(sym) << endl;
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    cout << "Map (@ = your room):" << endl;
    for (int f = NUM_FLOORS; f >= 1; f--)
    {
        cout << "F" << f << ":";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
        {
            if (f == playerFloor && r == playerRoom)
                cout << " (@) ";
            else
                cout << " (.) ";
        }
        cout << endl;
    }
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    cout << "Checklist:" << endl;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        if (objectives[i])
            cout << "  YES  ";
        else
            cout << "  no   ";
        cout << checklistLabel[i] << endl;
    }
}

