#include "logger.h"
#include "util.h"
#include <fstream>
#include <iostream>

using namespace std;

const int MAX_SAVE_ROWS = 80;

static void copyText(char* dest, const char* src)
{
    int i = 0;
    while (src[i] != '\0' && i < MAX_LINE_LEN - 1)
    {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

static bool isSafeNumberText(const char* text)
{
    if (text == 0 || text[0] == '\0')
        return false;

    int len = 0;
    while (text[len] != '\0')
    {
        if (text[len] < '0' || text[len] > '9')
            return false;
        len++;
        if (len > MAX_SAVE_NUMBER_DIGITS)
            return false;
    }
    return true;
}

static bool parseIntText(const char* text, int& number)
{
    if (!isSafeNumberText(text))
        return false;

    number = 0;
    for (int i = 0; text[i] != '\0'; i++)
        number = number * 10 + (text[i] - '0');
    return true;
}

static bool lookupKey(char keys[][MAX_LINE_LEN], char values[][MAX_LINE_LEN],
                      int total, const char* wanted, char* foundValue)
{
    for (int i = 0; i < total; i++)
    {
        if (stringEquals(keys[i], wanted))
        {
            copyText(foundValue, values[i]);
            return true;
        }
    }
    return false;
}

static bool lookupInt(char keys[][MAX_LINE_LEN], char values[][MAX_LINE_LEN],
                      int total, const char* wanted, int& number)
{
    char text[MAX_LINE_LEN];
    if (!lookupKey(keys, values, total, wanted, text))
        return false;
    return parseIntText(text, number);
}

static void makeObjectiveKey(char* out, int index)
{
    const char* prefix = "OBJECTIVE_";
    int p = 0;
    while (prefix[p] != '\0')
    {
        out[p] = prefix[p];
        p++;
    }
    if (index < 10)
    {
        out[p] = (char)('0' + index);
        out[p + 1] = '\0';
    }
    else
    {
        out[p] = (char)('0' + (index / 10));
        out[p + 1] = (char)('0' + (index % 10));
        out[p + 2] = '\0';
    }
}

static void makeRoomKey(char* out, int floor, int room)
{
    out[0] = 'R';
    out[1] = 'O';
    out[2] = 'O';
    out[3] = 'M';
    out[4] = '_';
    out[5] = (char)('0' + floor);
    out[6] = '_';
    out[7] = (char)('0' + room);
    out[8] = '\0';
}

static bool readSaveRows(const char* filename,
                         char keys[][MAX_LINE_LEN],
                         char values[][MAX_LINE_LEN],
                         int& rows)
{
    ifstream inFile(filename);
    if (!inFile.is_open())
        return false;

    rows = 0;
    char line[MAX_LINE_LEN];
    while (inFile.getline(line, MAX_LINE_LEN))
    {
        trimWhitespace(line);
        if (line[0] == '\0')
            continue;
        if (rows >= MAX_SAVE_ROWS)
            return false;

        int colon = -1;
        for (int i = 0; line[i] != '\0'; i++)
        {
            if (line[i] == ':')
            {
                colon = i;
                break;
            }
        }
        if (colon < 0)
            return false;

        int k = 0;
        for (int i = 0; i < colon && k < MAX_LINE_LEN - 1; i++)
        {
            keys[rows][k] = line[i];
            k++;
        }
        keys[rows][k] = '\0';

        int v = 0;
        for (int i = colon + 1; line[i] != '\0' && v < MAX_LINE_LEN - 1; i++)
        {
            values[rows][v] = line[i];
            v++;
        }
        values[rows][v] = '\0';

        trimWhitespace(keys[rows]);
        trimWhitespace(values[rows]);
        rows++;
    }
    inFile.close();
    return true;
}

static bool applySaveRows(char keys[][MAX_LINE_LEN], char values[][MAX_LINE_LEN], int rows,
                          int& playerFloor, int& playerRoom,
                          int& energy, int& time, int& score,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    int fTmp = 0;
    int rTmp = 0;
    int eTmp = 0;
    int tTmp = 0;
    int sTmp = 0;
    int tripsTmp = 0;
    int bagCount = 0;

    if (!lookupInt(keys, values, rows, "FLOOR", fTmp))
        return false;
    if (!lookupInt(keys, values, rows, "ROOM", rTmp))
        return false;
    if (!lookupInt(keys, values, rows, "ENERGY", eTmp))
        return false;
    if (!lookupInt(keys, values, rows, "TIME", tTmp))
        return false;
    if (!lookupInt(keys, values, rows, "SCORE", sTmp))
        return false;
    if (!lookupInt(keys, values, rows, "EMERGENCY_TRIPS", tripsTmp))
        return false;
    if (!lookupInt(keys, values, rows, "INVENTORY_COUNT", bagCount))
        return false;

    if (fTmp < 1 || fTmp > NUM_FLOORS)
        return false;
    if (rTmp < 1 || rTmp > ROOMS_PER_FLOOR)
        return false;
    if (eTmp < 0 || eTmp > MAX_ENERGY)
        return false;
    if (tTmp < 0 || tTmp > MAX_TIME)
        return false;
    if (tripsTmp < 0 || tripsTmp > MAX_EMERGENCY_TRIPS)
        return false;
    if (bagCount < 0 || bagCount > MAX_INVENTORY_CAPACITY)
        return false;

    char bagLine[MAX_LINE_LEN];
    if (!lookupKey(keys, values, rows, "INVENTORY", bagLine))
        return false;

    char bagTmp[MAX_INVENTORY_CAPACITY];
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        bagTmp[i] = '\0';

    if (bagCount == 0)
    {
        if (!stringEquals(bagLine, "NONE"))
            return false;
    }
    else
    {
        int len = 0;
        while (bagLine[len] != '\0')
            len++;
        if (len != bagCount)
            return false;
        for (int i = 0; i < bagCount; i++)
            bagTmp[i] = bagLine[i];
    }

    bool objTmp[NUM_OBJECTIVES];
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        char name[MAX_LINE_LEN];
        char yesNo[MAX_LINE_LEN];
        makeObjectiveKey(name, i);
        if (!lookupKey(keys, values, rows, name, yesNo))
            return false;
        if (stringEquals(yesNo, "YES"))
            objTmp[i] = true;
        else if (stringEquals(yesNo, "NO"))
            objTmp[i] = false;
        else
            return false;
    }

    char roomsTmp[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int countsTmp[NUM_FLOORS][ROOMS_PER_FLOOR];

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            countsTmp[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomsTmp[f][r][e] = '\0';

            char name[MAX_LINE_LEN];
            char text[MAX_LINE_LEN];
            makeRoomKey(name, f + 1, r + 1);
            if (!lookupKey(keys, values, rows, name, text))
                return false;

            int len = 0;
            while (text[len] != '\0')
                len++;
            if (len > MAX_ENTITIES_PER_ROOM)
                return false;

            countsTmp[f][r] = len;
            for (int e = 0; e < len; e++)
                roomsTmp[f][r][e] = text[e];
        }
    }

    playerFloor = fTmp;
    playerRoom = rTmp;
    energy = eTmp;
    time = tTmp;
    score = sTmp;
    emergencyTripsLeft = tripsTmp;
    inventoryCount = bagCount;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = bagTmp[i];
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = objTmp[i];

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = countsTmp[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomEntities[f][r][e] = roomsTmp[f][r][e];
        }
    }

    return true;
}

bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if (filename == 0)
        return false;

    ofstream outFile(filename);
    if (!outFile.is_open())
    {
        cout << "Could not write " << filename << endl;
        cout << "Tip: run from the project root and make sure out/ exists." << endl;
        return false;
    }

    outFile << "FLOOR: " << playerFloor << "\n";
    outFile << "ROOM: " << playerRoom << "\n";
    outFile << "ENERGY: " << energy << "\n";
    outFile << "TIME: " << time << "\n";
    outFile << "SCORE: " << score << "\n";
    outFile << "EMERGENCY_TRIPS: " << emergencyTripsLeft << "\n";
    outFile << "INVENTORY_COUNT: " << inventoryCount << "\n";

    outFile << "INVENTORY: ";
    if (inventoryCount <= 0)
        outFile << "NONE";
    else
    {
        for (int i = 0; i < inventoryCount; i++)
            outFile << inventory[i];
    }
    outFile << "\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        outFile << "OBJECTIVE_" << i << ": ";
        if (objectives[i])
            outFile << "YES\n";
        else
            outFile << "NO\n";
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            outFile << "ROOM_" << (f + 1) << "_" << (r + 1) << ": ";
            for (int e = 0; e < entityCounts[f][r]; e++)
                outFile << roomEntities[f][r][e];
            outFile << "\n";
        }
    }

    return true;
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if (filename == 0)
        return false;

    char keys[MAX_SAVE_ROWS][MAX_LINE_LEN];
    char values[MAX_SAVE_ROWS][MAX_LINE_LEN];
    int rows = 0;

    if (!readSaveRows(filename, keys, values, rows))
        return false;

    return applySaveRows(keys, values, rows,
                         playerFloor, playerRoom, energy, time, score,
                         inventory, inventoryCount, objectives, emergencyTripsLeft,
                         roomEntities, entityCounts);
}

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory,
                            int validMoves, int inspectCount, int pickupCount,
                            int useCount, int invalidCommands, int emergencyTripsUsed)
{
    const char* labels[NUM_OBJECTIVES] = {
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

    if (filename == 0)
        return;

    ofstream outFile(filename);
    if (!outFile.is_open())
    {
        cout << "Could not write " << filename << endl;
        return;
    }

    if (victory)
        outFile << "RESULT: VICTORY\n";
    else
        outFile << "RESULT: DEFEAT\n";

    outFile << "SCORE: " << score << "\n";
    outFile << "REMAINING_ENERGY: " << remainingEnergy << "\n";
    outFile << "REMAINING_TIME: " << remainingTime << "\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        outFile << "OBJECTIVE_" << i << ": ";
        if (objectives[i])
            outFile << "YES";
        else
            outFile << "NO";
        outFile << " " << labels[i] << "\n";
    }

    outFile << "SESSION_AUDIT:\n";
    outFile << "VALID_MOVES: " << validMoves << "\n";
    outFile << "INSPECTS: " << inspectCount << "\n";
    outFile << "PICKUPS: " << pickupCount << "\n";
    outFile << "USES: " << useCount << "\n";
    outFile << "INVALID_COMMANDS: " << invalidCommands << "\n";
    outFile << "EMERGENCY_TRIPS_USED: " << emergencyTripsUsed << "\n";
}

