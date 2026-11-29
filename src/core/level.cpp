#include "level.h"
#include "util.h"
#include <iostream>
#include <fstream>
#include <cstring>

using namespace std;

const char* getEntityName(char entitySymbol)
{
    if (entitySymbol == ENT_MASTER_KEY)
        return "Master Key";
    if (entitySymbol == ENT_ENERGY_PACK)
        return "Energy Pack";
    if (entitySymbol == ENT_EMERGENCY_TOOLKIT)
        return "Emergency Toolkit";
    if (entitySymbol == ENT_CLUE_4)
        return "Clue Digit 4";
    if (entitySymbol == ENT_FUSE)
        return "Fuse";
    if (entitySymbol == ENT_CAT)
        return "Stranded Cat";
    if (entitySymbol == ENT_CONTROL_PANEL)
        return "Control Panel Terminal";
    if (entitySymbol == ENT_LIFT_PASS)
        return "Lift Pass";
    if (entitySymbol == ENT_PASSENGER)
        return "Stranded Passenger";
    if (entitySymbol == ENT_MEDICAL_KIT)
        return "Medical Kit";
    if (entitySymbol == ENT_EMERGENCY_CARD)
        return "Emergency Access Card";
    if (entitySymbol == ENT_CLUE_2)
        return "Clue Digit 2";
    if (entitySymbol == ENT_CLUE_7)
        return "Clue Digit 7";
    if (entitySymbol == ENT_CABINET_TRAIN_KEY)
        return "Cabinet / Train Key";
    if (entitySymbol == ENT_CAT_CARRIER)
        return "Cat Carrier";
    if (entitySymbol == ENT_OBSERVATION_TOKEN)
        return "Observation Token";
    if (entitySymbol == 'K')
        return "Train Key";
    return "Unknown Entity";
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    (void)horizontalConn;

    if (startFloor < 1 || startFloor > NUM_FLOORS)
        return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
        return false;

    if (startFloor > 3 || (startFloor == 3 && startRoom >= 2))
    {
        cout << "Warning: from this room the Master Key / Fuse path "
             << "may be blocked." << endl;
    }
    return true;
}

static bool digitsOnly(const char* text)
{
    if (text == 0 || text[0] == '\0')
        return false;
    for (int i = 0; text[i] != '\0'; i++)
    {
        if (text[i] < '0' || text[i] > '9')
            return false;
    }
    return true;
}

static bool parseIntText(const char* text, int& number)
{
    if (!digitsOnly(text))
        return false;

    number = 0;
    for (int i = 0; text[i] != '\0'; i++)
        number = number * 10 + (text[i] - '0');
    return true;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)
{
    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = '\0';
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = false;

    ifstream file(filename);
    if (!file.is_open())
    {
        cout << "Error: Could not open initial state file: " << filename << endl;
        return false;
    }

    char line[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN))
    {
        char* colon = strchr(line, ':');
        if (colon == 0)
            continue;

        char* value = colon + 1;
        *colon = '\0';
        trimWhitespace(line);
        trimWhitespace(value);

        if (stringEquals(line, "INITIAL_ENERGY"))
        {
            if (!parseIntText(value, energy))
                return false;
        }
        else if (stringEquals(line, "INITIAL_TIME"))
        {
            if (!parseIntText(value, time))
                return false;
        }
        else if (stringEquals(line, "INITIAL_SCORE"))
        {
            if (!parseIntText(value, score))
                return false;
        }
        else if (stringEquals(line, "PASSENGER_RESCUED"))
        {
            objectives[OBJ_PASSENGER_RESCUED] = stringEquals(value, "YES");
        }
        else if (stringEquals(line, "CAT_RESCUED"))
        {
            objectives[OBJ_CAT_SECURED] = stringEquals(value, "YES");
        }
        else if (stringEquals(line, "LIFT_PASS_COLLECTED"))
        {
            objectives[OBJ_LIFT_PASS] = stringEquals(value, "YES");
        }
        else if (stringEquals(line, "CABINET_UNLOCKED"))
        {
            objectives[OBJ_CABINET_UNLOCKED] = stringEquals(value, "YES");
        }
        else if (stringEquals(line, "FUSE_INSTALLED"))
        {
            objectives[OBJ_FUSE_INSTALLED] = stringEquals(value, "YES");
        }
        else if (stringEquals(line, "TRAIN_KEY_COLLECTED"))
        {
            objectives[OBJ_TRAIN_KEY] = stringEquals(value, "YES");
        }
        else if (stringEquals(line, "TRAIN_PREPARED"))
        {
            objectives[OBJ_TRAIN_PREPARED] = stringEquals(value, "YES");
        }
    }
    return true;
}

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream file(filename);
    if (!file.is_open())
    {
        cout << "Error: Could not open building map file: " << filename << endl;
        return false;
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
            horizontalConn[f][r] = CONN_NONE;
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomEntities[f][r][e] = ENT_NONE;
        }
    }

    const int MAX_MAP_LINES = 60;
    char lines[MAX_MAP_LINES][MAX_LINE_LEN];
    int lineCount = 0;
    while (lineCount < MAX_MAP_LINES && file.getline(lines[lineCount], MAX_LINE_LEN))
    {
        int len = (int)strlen(lines[lineCount]);
        if (len > 0 && lines[lineCount][len - 1] == '\r')
        {
            lines[lineCount][len - 1] = '\0';
            len--;
        }
        if (lines[lineCount][0] == '\0')
            break;
        lineCount++;
    }

    bool seen[NUM_FLOORS][ROOMS_PER_FLOOR];
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            seen[f][r] = false;
    }

    for (int i = 0; i < lineCount; i++)
    {
        int prevEnd = -1;
        int len = (int)strlen(lines[i]);
        for (int j = 0; j + 4 < len; j++)
        {
            char floorDigit = lines[i][j + 1];
            char roomDigit = lines[i][j + 4];
            bool looksLikeRoom =
                lines[i][j] == 'F' &&
                floorDigit >= '0' && floorDigit <= '9' &&
                lines[i][j + 2] == '-' &&
                lines[i][j + 3] == 'R' &&
                roomDigit >= '0' && roomDigit <= '9';

            if (!looksLikeRoom)
                continue;

            int floor = floorDigit - '0';
            int room = roomDigit - '0';
            if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR)
                continue;

            seen[floor - 1][room - 1] = true;

            if (room > 1 && prevEnd >= 0)
            {
                for (int k = prevEnd; k < j; k++)
                {
                    if (lines[i][k] == ' ')
                        continue;

                    if (lines[i][k] == 'L' && lines[i][k + 1] == '1')
                    {
                        horizontalConn[floor - 1][room - 2] = CONN_NONE;
                        break;
                    }
                    if (lines[i][k] == 'D')
                    {
                        horizontalConn[floor - 1][room - 2] = 'D';
                        break;
                    }
                    if (lines[i][k] == 'W')
                    {
                        horizontalConn[floor - 1][room - 2] = 'W';
                        break;
                    }
                    if (lines[i][k] == 'L')
                    {
                        horizontalConn[floor - 1][room - 2] = 'L';
                        break;
                    }
                    if (lines[i][k] == '#')
                    {
                        horizontalConn[floor - 1][room - 2] = '#';
                        break;
                    }
                }
            }

            prevEnd = j + 5;

            if (i + 1 < lineCount)
            {
                int entityIndex = 0;
                int nextLen = (int)strlen(lines[i + 1]);
                for (int k = j - 1; k <= j + 9 && k < nextLen; k++)
                {
                    char ch = lines[i + 1][k];
                    if (ch == ' ' || ch == '|')
                        continue;
                    if (stringEquals(getEntityName(ch), "Unknown Entity"))
                        continue;
                    if (entityIndex >= MAX_ENTITIES_PER_ROOM)
                        break;

                    roomEntities[floor - 1][room - 1][entityIndex] = ch;
                    entityCounts[floor - 1][room - 1] = entityIndex + 1;
                    entityIndex++;
                }
            }
        }
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            if (!seen[f][r])
            {
                cout << "Error: Missing room definition for Floor " << (f + 1)
                     << ", Room " << (r + 1) << endl;
                return false;
            }
        }
    }

    if (entityCounts[0][3] < MAX_ENTITIES_PER_ROOM)
    {
        int n = entityCounts[0][3];
        roomEntities[0][3][n] = ENT_ENERGY_PACK;
        entityCounts[0][3] = n + 1;
    }

    return true;
}
