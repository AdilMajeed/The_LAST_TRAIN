#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include "level.h"

// Terminal UI and dashboard rendering using primitive parameters
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft){
printHeader("PLAYER DASHBOARD");
std::cout << "Current Room: F"<< playerFloor + 1 << "-R"<< playerRoom + 1 << '\n';
std::cout << "Energy: " << energy<< " / " << MAX_ENERGY << '\n';
std::cout << "Time: " << time << " / " << MAX_TIME << '\n';
std::cout << "Score: " << score << '\n';
std::cout << "Emergency Trips Left: "<< emergencyTripsLeft << '\n';
std::cout << "Inventory:\n";
if (inventoryCount < 0 ||inventoryCount > MAX_INVENTORY_CAPACITY){
    std::cout << "Invalid inventory count.\n";
    return;
}

if (inventoryCount == 0){
    std::cout << "(empty)\n";
    return;
}
for (int i = 0; i < inventoryCount; i++){
    char symbol = inventory[i];
    std::cout << symbol << " - "<< getEntityName(symbol) << '\n';
    }
}

void renderRoomDetails(int floor, int room,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCount){
if (floor < 0 || floor >= NUM_FLOORS ||room < 0 || room >= ROOMS_PER_FLOOR){
    std::cout << "Invalid floor or room.\n";
    return;
}
std::cout << "F" << floor + 1 << "-R" << room + 1 << '\n';
if (entityCount <= 0){
   std::cout << "Nothing of interest here.\n";
   return;
 }
int count = entityCount;
if (count > MAX_ENTITIES_PER_ROOM){
        count = MAX_ENTITIES_PER_ROOM;
}
for (int i = 0; i < count; i++){
    char symbol = roomEntities[floor][room][i];
    std::cout << symbol << " - "<< getEntityName(symbol) << '\n';
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom){
for (int floor = NUM_FLOORS - 1; floor >= 0; floor--){
    std::cout << "F" << floor + 1 << " ";
    for (int room = 0; room < ROOMS_PER_FLOOR; room++){
        if (floor == playerFloor && room == playerRoom) {
            std::cout << "[P]";
            }
            else
            {
            std::cout << "[ ]";
            }
     if (room < ROOMS_PER_FLOOR - 1) {
         std::cout << " ";
        }
     }

     std::cout << '\n';
  }
}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]){
static const char* const labels[NUM_OBJECTIVES] = {
        "Master Key",
        "Clue 4",
        "Clue 2",
        "Clue 7",
        "Cabinet unlocked",
        "Train Key",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass",
        "Lift 2 active",
        "Passenger rescued",
        "Cat carrier",
        "Cat secured","Train prepared",
        "Mission won","Mission failed"
    };

    for (int i = 0; i < NUM_OBJECTIVES; i++){
        std::cout << (objectives[i] ? "[X] " : "[ ] ")
                  << labels[i] << '\n';
    }
}
