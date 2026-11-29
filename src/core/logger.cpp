#include "logger.h"
#include "util.h"
#include <fstream>
#include <iostream>
#include <string>

// File persistence for savegame.txt and game_summary.txt using primitive variables
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
        if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY){
        std::cout << "Invalid inventory count.\n";
        return false;
    }

    for (int f = 0; f < NUM_FLOORS; f++){
        for (int r = 0; r < ROOMS_PER_FLOOR; r++){
            if (entityCounts[f][r] < 0 ||
                entityCounts[f][r] > MAX_ENTITIES_PER_ROOM){
        std::cout << "Invalid room entity count.\n";
        return false;
       }
    }
 }
    std::ofstream out(filename);
    if (!out.is_open())
    {
        std::cout << "Error opening file: " << filename << '\n';
        return false;
    }
    out << "PLAYER_FLOOR " << playerFloor << '\n';
    out << "PLAYER_ROOM " << playerRoom << '\n';
    out << "ENERGY " << energy << '\n';
    out << "TIME " << time << '\n';
    out << "SCORE " << score << '\n';
    out << "EMERGENCY_TRIPS " << emergencyTripsLeft << '\n';
   out << "INVENTORY_COUNT " << inventoryCount << '\n';
  out << "INVENTORY";
 for (int i = 0; i < inventoryCount; i++){
  out << " " << inventory[i];
  }
out << '\n';
out << "OBJECTIVES";
for (int i = 0; i < NUM_OBJECTIVES; i++){
     out << " " << objectives[i];
    }
   out << '\n';
  for (int f = 0; f < NUM_FLOORS; f++){
  for (int r = 0; r < ROOMS_PER_FLOOR; r++){
      if (entityCounts[f][r] > 0) {
           out << "ROOM " << f << " " << r << " " << entityCounts[f][r];
    for (int i = 0; i < entityCounts[f][r]; i++){
        out << " " << roomEntities[f][r][i];
       }
     out << '\n';
    }
  }
}
out.close();
if (out.good()){
   return true;
    }
return false;
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
        std::ifstream in(filename);

    if (!in.is_open())
    {
        std::cout << "Error opening file: " << filename << '\n';
        return false;
    }

    int tmpFloor, tmpRoom, tmpEnergy, tmpTime;
    int tmpScore, tmpTrips, tmpCount;

    char tmpInv[MAX_INVENTORY_CAPACITY];
    bool tmpObj[NUM_OBJECTIVES];

    char tmpEnt[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tmpCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            tmpCounts[f][r] = 0;
        }
    }

    std::string label;

    if (!(in >> label >> tmpFloor) || label != "PLAYER_FLOOR")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (!(in >> label >> tmpRoom) || label != "PLAYER_ROOM")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (!(in >> label >> tmpEnergy) || label != "ENERGY")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (!(in >> label >> tmpTime) || label != "TIME")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (!(in >> label >> tmpScore) || label != "SCORE")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (!(in >> label >> tmpTrips) || label != "EMERGENCY_TRIPS")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (!(in >> label >> tmpCount) || label != "INVENTORY_COUNT")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (tmpCount < 0 || tmpCount > MAX_INVENTORY_CAPACITY)
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    if (!(in >> label) || label != "INVENTORY")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    for (int i = 0; i < tmpCount; i++)
    {
        if (!(in >> tmpInv[i]))
        {
            std::cout << "Corrupt save file.\n";
            return false;
        }
    }

    if (!(in >> label) || label != "OBJECTIVES")
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int value;

        if (!(in >> value) || (value != 0 && value != 1))
        {
            std::cout << "Corrupt save file.\n";
            return false;
        }

        tmpObj[i] = (value == 1);
    }

    while (in >> label)
    {
        if (label != "ROOM")
        {
            std::cout << "Corrupt save file.\n";
            return false;
        }

        int f, r, n;

        if (!(in >> f >> r >> n))
        {
            std::cout << "Corrupt save file.\n";
            return false;
        }

        if (f < 0 || f >= NUM_FLOORS ||
            r < 0 || r >= ROOMS_PER_FLOOR ||
            n < 0 || n > MAX_ENTITIES_PER_ROOM)
        {
            std::cout << "Corrupt save file.\n";
            return false;
        }

        for (int i = 0; i < n; i++)
        {
            if (!(in >> tmpEnt[f][r][i]))
            {
                std::cout << "Corrupt save file.\n";
                return false;
            }
        }

        tmpCounts[f][r] = n;
    }

    if (tmpFloor < 0 || tmpFloor >= NUM_FLOORS ||
        tmpRoom < 0 || tmpRoom >= ROOMS_PER_FLOOR ||
        tmpEnergy < 0 || tmpEnergy > MAX_ENERGY ||
        tmpTime < 0 || tmpTime > MAX_TIME ||
        tmpTrips < 0)
    {
        std::cout << "Corrupt save file.\n";
        return false;
    }

    playerFloor = tmpFloor;
    playerRoom = tmpRoom;
    energy = tmpEnergy;
    time = tmpTime;
    score = tmpScore;
    emergencyTripsLeft = tmpTrips;
    inventoryCount = tmpCount;

    for (int i = 0; i < inventoryCount; i++)
    {
        inventory[i] = tmpInv[i];
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = tmpObj[i];
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = tmpCounts[f][r];

            for (int i = 0; i < tmpCounts[f][r]; i++)
            {
                roomEntities[f][r][i] = tmpEnt[f][r][i];
            }
        }
    }

    return true;
}

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    std::ofstream out(filename);

    if (!out.is_open())
    {
        std::cout << "Error opening file: " << filename << '\n';
        return;
    }

    out << "THE LAST TRAIN - GAME SUMMARY\n";

    if (victory)
    {
        out << "Result: VICTORY\n";
    }
    else
    {
        out << "Result: DEFEAT\n";
    }

    out << "Final Score: " << score << '\n';
    out << "Remaining Energy: " << remainingEnergy << '\n';
    out << "Remaining Time: " << remainingTime << '\n';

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
        "Cat secured",
        "Train prepared",
        "Mission won",
        "Mission failed"
    };

    int completed = 0;

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        out << (objectives[i] ? "[X] " : "[ ] ")
            << labels[i] << '\n';

        if (objectives[i])
        {
            completed++;
        }
    }

    out << "Objectives completed: "
        << completed << " / " << NUM_OBJECTIVES << '\n';

    out.close();
}
