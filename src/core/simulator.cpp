#include "simulator.h"
#include "level.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>

using namespace std;

static char lastNote[MAX_LINE_LEN] = "Rescue the passenger and the cat, then board the train.";

static int goodMoves = 0;
static int badCommands = 0;
static int inspectCount = 0;
static int pickupCount = 0;
static int useCount = 0;
static int emergencyTripsUsed = 0;

static void putNote(const char* text)
{
    int i = 0;
    if (text == 0)
    {
        lastNote[0] = '\0';
        return;
    }
    while (text[i] != '\0' && i < MAX_LINE_LEN - 1)
    {
        lastNote[i] = text[i];
        i++;
    }
    lastNote[i] = '\0';
}

static bool nextWord(const char* line, int& index, char* outWord, int maxLen)
{
    if (line == 0 || outWord == 0 || maxLen <= 0)
        return false;

    while (line[index] == ' ' || line[index] == '\t')
        index++;

    if (line[index] == '\0')
    {
        outWord[0] = '\0';
        return false;
    }

    int w = 0;
    while (line[index] != '\0' && line[index] != ' ' && line[index] != '\t')
    {
        if (w < maxLen - 1)
        {
            outWord[w] = line[index];
            w++;
        }
        index++;
    }
    outWord[w] = '\0';
    return true;
}

static bool readLineSafe(char* lineBuf)
{
    if (!cin.getline(lineBuf, MAX_LINE_LEN))
    {
        if (cin.eof())
            return false;
        cin.clear();
        char throwAway = '\0';
        while (cin.get(throwAway) && throwAway != '\n')
        {
        }
        lineBuf[0] = '\0';
        return true;
    }
    return true;
}

static bool wordToInt(const char* word, int& number)
{
    if (word == 0 || word[0] == '\0')
        return false;

    int len = 0;
    number = 0;
    while (word[len] != '\0')
    {
        if (word[len] < '0' || word[len] > '9')
            return false;
        if (len >= MAX_SAVE_NUMBER_DIGITS)
            return false;
        number = number * 10 + (word[len] - '0');
        len++;
    }
    return true;
}

static int indexOfSymbol(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         int floor, int room, int entityCount, char symbol)
{
    if (floor < 1 || floor > NUM_FLOORS)
        return -1;
    if (room < 1 || room > ROOMS_PER_FLOOR)
        return -1;

    int fi = floor - 1;
    int ri = room - 1;
    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[fi][ri][i] == symbol)
            return i;
    }
    return -1;
}

static void deleteSymbolAt(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int floor, int room, int& entityCount, int index)
{
    int fi = floor - 1;
    int ri = room - 1;
    for (int i = index; i < entityCount - 1; i++)
        roomEntities[fi][ri][i] = roomEntities[fi][ri][i + 1];

    entityCount = entityCount - 1;
    roomEntities[fi][ri][entityCount] = '\0';
}

static bool staysInRoom(char symbol)
{
    if (symbol == ENT_CAT)
        return true;
    if (symbol == ENT_PASSENGER)
        return true;
    if (symbol == ENT_CONTROL_PANEL)
        return true;
    if (symbol == ENT_CABINET_TRAIN_KEY)
        return true;
    if (symbol == ENT_CLUE_4 || symbol == ENT_CLUE_2 || symbol == ENT_CLUE_7)
        return true;
    return false;
}

static void endSession(int score, int energy, int time, bool objectives[NUM_OBJECTIVES], bool victory)
{
    writeGameSummaryReport("out/game_summary.txt", score, energy, time, objectives, victory,
                           goodMoves, inspectCount, pickupCount,
                           useCount, badCommands, emergencyTripsUsed);

    cout << lastNote << endl;
    if (victory)
        cout << "Mission complete. You caught the last train." << endl;
    else if (objectives[OBJ_MISSION_FAILED])
        cout << "Mission failed." << endl;

    cout << "Final score " << score
              << " | energy " << energy
              << " | time " << time << endl;
    cout << "Wrote out/game_summary.txt" << endl;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational)
{
    char linkKind = CONN_NONE;

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, linkKind))
    {
        putNote("No path to that room from here.");
        return false;
    }

    if (linkKind == '1' && !canUseLift1(currentFloor, targetFloor))
    {
        putNote("Lift 1 cannot go to that floor.");
        return false;
    }
    if (linkKind == '2' && !canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft))
    {
        putNote("Lift 2 is offline. Install fuse + carry Lift Pass, or spend an emergency trip.");
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, linkKind, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational))
    {
        if (linkKind == CONN_LOCKED_DOOR)
            putNote("Locked. Bring the Master Key.");
        else
            putNote("You cannot enter that way.");
        return false;
    }

    if (linkKind == CONN_DOOR || linkKind == CONN_LOCKED_DOOR || linkKind == 'S')
    {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
    }
    else if (linkKind == CONN_WINDOW)
    {
        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
    }
    else if (linkKind == '1' || linkKind == '2')
    {
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
    }
    else
    {
        putNote("No path to that room from here.");
        return false;
    }

    if (linkKind == '2' && !lift2Operational)
    {
        emergencyTripsLeft = emergencyTripsLeft - 1;
        emergencyTripsUsed = emergencyTripsUsed + 1;
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    putNote("Moved to the new room.");
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score)
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
    {
        putNote("Invalid room.");
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    if (currentFloor == 3 && currentRoom == 2)
    {
        if (indexOfSymbol(roomEntities, currentFloor, currentRoom, entityCount, ENT_CLUE_4) >= 0 &&
            !objectives[OBJ_CLUE_4])
        {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            putNote("Clue digit found: 4");
            return true;
        }
    }

    if (currentFloor == 4 && currentRoom == 3)
    {
        if (indexOfSymbol(roomEntities, currentFloor, currentRoom, entityCount, ENT_CLUE_2) >= 0 &&
            !objectives[OBJ_CLUE_2])
        {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            putNote("Clue digit found: 2");
            return true;
        }
    }

    if (currentFloor == 5 && currentRoom == 1)
    {
        if (indexOfSymbol(roomEntities, currentFloor, currentRoom, entityCount, ENT_CLUE_7) >= 0 &&
            !objectives[OBJ_CLUE_7])
        {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            putNote("Clue digit found: 7");
            return true;
        }
    }

    putNote("You inspected the room. No new clue.");
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{
    int spot = indexOfSymbol(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol);
    if (spot < 0)
    {
        putNote("That item is not in this room.");
        return false;
    }
    if (staysInRoom(itemSymbol))
    {
        putNote("That cannot be picked up. Try inspect or use instead.");
        return false;
    }
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        putNote("Inventory is full.");
        return false;
    }

    deleteSymbolAt(roomEntities, currentFloor, currentRoom, entityCount, spot);
    addItem(inventory, inventoryCount, itemSymbol);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY])
    {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
        putNote("Master Key added to inventory.");
    }
    else if (itemSymbol == ENT_ENERGY_PACK)
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        removeItem(inventory, inventoryCount, ENT_ENERGY_PACK);
        putNote("Energy Pack used. Energy restored.");
    }
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        removeItem(inventory, inventoryCount, ENT_EMERGENCY_TOOLKIT);
        putNote("Emergency Toolkit used. Energy restored.");
    }
    else if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        removeItem(inventory, inventoryCount, ENT_OBSERVATION_TOKEN);
        putNote("Observation Token used. Time restored.");
    }
    else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS])
    {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
        if (objectives[OBJ_FUSE_INSTALLED])
            objectives[OBJ_LIFT2_ACTIVE] = true;
        putNote("Lift Pass collected.");
    }
    else if (itemSymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
        putNote("Fuse collected.");
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
        putNote("Cat Carrier collected.");
    }
    else if (itemSymbol == ENT_EMERGENCY_CARD)
    {
        putNote("Emergency Access Card collected.");
    }
    else if (itemSymbol == ENT_MEDICAL_KIT)
    {
        putNote("Medical Kit collected.");
    }
    else
    {
        putNote("Item collected.");
    }

    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        putNote("You do not have that item.");
        return false;
    }

    if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            putNote("Install the fuse at the control panel (F3-R4).");
            return false;
        }
        if (objectives[OBJ_FUSE_INSTALLED])
        {
            putNote("Fuse is already installed.");
            return false;
        }

        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))
        {
            putNote("Could not install the fuse.");
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        if (objectives[OBJ_LIFT_PASS])
            putNote("Fuse installed. Lift 2 is powered.");
        else
            putNote("Fuse installed. Still need the Lift Pass.");
        return true;
    }

    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1)
        {
            putNote("Use the Medical Kit on the passenger in F4-R1.");
            return false;
        }
        if (objectives[OBJ_PASSENGER_RESCUED])
        {
            putNote("Passenger is already rescued.");
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        putNote("Passenger rescued.");
        return true;
    }

    if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3)
        {
            putNote("Use the Cat Carrier on the cat in F3-R3.");
            return false;
        }
        if (objectives[OBJ_CAT_SECURED])
        {
            putNote("Cat is already secured.");
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        putNote("Cat secured.");
        return true;
    }

    if (itemSymbol == 'K')
    {
        if (currentFloor != 5 || currentRoom != 2)
        {
            putNote("Board at the platform F5-R2.");
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED])
        {
            putNote("Rescue passenger and secure cat before boarding.");
            return false;
        }
        if (objectives[OBJ_MISSION_WON])
        {
            putNote("You already boarded.");
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, 'K');
        objectives[OBJ_TRAIN_PREPARED] = true;
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        putNote("Train prepared and boarded.");
        return true;
    }

    putNote("That item cannot be used here.");
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    if (currentFloor != 5 || currentRoom != 1)
    {
        putNote("The cabinet is in F5-R1.");
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        putNote("Cabinet already unlocked.");
        return false;
    }

    int spot = indexOfSymbol(roomEntities, currentFloor, currentRoom, entityCount, ENT_CABINET_TRAIN_KEY);
    if (spot < 0)
    {
        putNote("No cabinet in this room.");
        return false;
    }

    if (code == 0 || !stringEquals(code, "427"))
    {
        putNote("Wrong code.");
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
    {
        putNote("Find all three clue digits first.");
        return false;
    }
    if (!verifyCabinetCode(code, objectives))
    {
        putNote("Cabinet stays locked.");
        return false;
    }

    deleteSymbolAt(roomEntities, currentFloor, currentRoom, entityCount, spot);
    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    putNote("Cabinet unlocked.");
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_MISSION_WON])
        return true;
    if (energy <= 0)
        return true;
    if (time <= 0)
        return true;
    return false;
}

static void showFrame(int playerFloor, int playerRoom, int energy, int time, int score,
                      const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                      int emergencyTripsLeft,
                      const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                      const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                      const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],
                      const bool objectives[NUM_OBJECTIVES], bool lift2Operational)
{
    clearScreen();
    renderAsciiBuilding(playerFloor, playerRoom);
    renderDashboard(playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, emergencyTripsLeft);
    renderRoomDetails(playerFloor, playerRoom, roomEntities,
                      entityCounts[playerFloor - 1][playerRoom - 1]);

    cout << "Possible exits: ";
    bool printed = false;
    for (int f = 1; f <= NUM_FLOORS; f++)
    {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
        {
            char kind = CONN_NONE;
            if (!isDirectlyConnected(playerFloor, playerRoom, f, r, horizontalConn, kind))
                continue;
            if (!canTraverse(f, r, kind, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))
                continue;

            if (printed)
                cout << ", ";
            cout << "F" << f << "-R" << r << "[" << kind << "]";
            printed = true;
        }
    }
    if (!printed)
        cout << "none";
    cout << endl;

    renderObjectivesChecklist(objectives);
    cout << lastNote << endl;
    cout << "Type: move f r | inspect | collect X | use X | unlock code | save | load | quit"
              << endl;
    cout << "> ";
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    goodMoves = 0;
    badCommands = 0;
    inspectCount = 0;
    pickupCount = 0;
    useCount = 0;
    emergencyTripsUsed = 0;

    printHeader("THE LAST TRAIN");
    cout << "Choose start floor and room (example: 1 2)" << endl;

    while (true)
    {
        char line[MAX_LINE_LEN];
        if (!readLineSafe(line))
        {
            putNote("Input ended.");
            endSession(score, energy, time, objectives, false);
            return;
        }

        trimWhitespace(line);
        if (line[0] == '\0')
            continue;

        int pos = 0;
        char w1[MAX_LINE_LEN];
        char w2[MAX_LINE_LEN];
        if (!nextWord(line, pos, w1, MAX_LINE_LEN))
            continue;

        int sf = 0;
        int sr = 0;
        if (!nextWord(line, pos, w2, MAX_LINE_LEN) ||
            !wordToInt(w1, sf) || !wordToInt(w2, sr))
        {
            cout << "Please type two numbers, for example: 1 2" << endl;
            continue;
        }

        if (!validateStartingRoom(sf, sr, horizontalConn))
        {
            cout << "Floor must be 1-5 and room must be 1-4." << endl;
            continue;
        }

        playerFloor = sf;
        playerRoom = sr;
        break;
    }

    while (true)
    {
        bool liftReady = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
        objectives[OBJ_LIFT2_ACTIVE] = liftReady;

        showFrame(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts,
                  objectives, liftReady);

        char line[MAX_LINE_LEN];
        if (!readLineSafe(line))
        {
            putNote("Input ended.");
            endSession(score, energy, time, objectives, objectives[OBJ_MISSION_WON]);
            return;
        }

        trimWhitespace(line);
        if (line[0] == '\0')
            continue;

        int pos = 0;
        char cmd[MAX_LINE_LEN];
        if (!nextWord(line, pos, cmd, MAX_LINE_LEN))
            continue;

        bool acted = false;

        if (stringEquals(cmd, "quit"))
        {
            putNote("You quit the mission.");
            endSession(score, energy, time, objectives, objectives[OBJ_MISSION_WON]);
            return;
        }
        else if (stringEquals(cmd, "move"))
        {
            char a[MAX_LINE_LEN];
            char b[MAX_LINE_LEN];
            int tf = 0;
            int tr = 0;
            if (!nextWord(line, pos, a, MAX_LINE_LEN) ||
                !nextWord(line, pos, b, MAX_LINE_LEN) ||
                !wordToInt(a, tf) || !wordToInt(b, tr))
            {
                putNote("Usage: move floor room");
                badCommands++;
            }
            else if (handleMoveCommand(tf, tr, playerFloor, playerRoom,
                                       energy, time, horizontalConn, inventory, inventoryCount,
                                       emergencyTripsLeft, liftReady))
            {
                goodMoves++;
                acted = true;
            }
            else
            {
                badCommands++;
            }
        }
        else if (stringEquals(cmd, "inspect"))
        {
            int count = entityCounts[playerFloor - 1][playerRoom - 1];
            if (handleInspectCommand(playerFloor, playerRoom, energy, time,
                                     roomEntities, count, objectives, score))
            {
                inspectCount++;
                acted = true;
            }
            else
                badCommands++;
        }
        else if (stringEquals(cmd, "collect"))
        {
            char token[MAX_LINE_LEN];
            if (!nextWord(line, pos, token, MAX_LINE_LEN) || token[0] == '\0' || token[1] != '\0')
            {
                putNote("Usage: collect symbol");
                badCommands++;
            }
            else
            {
                char symbol = token[0];
                int& count = entityCounts[playerFloor - 1][playerRoom - 1];
                if (handleCollectCommand(symbol, playerFloor, playerRoom, energy, time, score,
                                         roomEntities, count, inventory, inventoryCount, objectives))
                {
                    if (symbol == ENT_EMERGENCY_CARD)
                        emergencyTripsLeft = MAX_EMERGENCY_TRIPS;
                    pickupCount++;
                    acted = true;
                }
                else
                {
                    badCommands++;
                }
            }
        }
        else if (stringEquals(cmd, "use"))
        {
            char token[MAX_LINE_LEN];
            if (!nextWord(line, pos, token, MAX_LINE_LEN) || token[0] == '\0' || token[1] != '\0')
            {
                putNote("Usage: use symbol");
                badCommands++;
            }
            else if (handleUseCommand(token[0], playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives))
            {
                useCount++;
                acted = true;
            }
            else
            {
                badCommands++;
            }
        }
        else if (stringEquals(cmd, "unlock"))
        {
            char code[MAX_LINE_LEN];
            if (!nextWord(line, pos, code, MAX_LINE_LEN))
            {
                putNote("Usage: unlock 427");
                badCommands++;
            }
            else if (playerFloor != 5 || playerRoom != 1)
            {
                putNote("The cabinet is in F5-R1.");
                badCommands++;
            }
            else if (inventoryCount >= MAX_INVENTORY_CAPACITY)
            {
                putNote("Inventory is full.");
                badCommands++;
            }
            else
            {
                int& count = entityCounts[playerFloor - 1][playerRoom - 1];
                if (handleUnlockCabinetCommand(code, playerFloor, playerRoom,
                                               objectives, score, roomEntities, count))
                {
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                    addItem(inventory, inventoryCount, 'K');
                    putNote("Cabinet open. Train Key taken.");
                    useCount++;
                    acted = true;
                }
                else
                {
                    badCommands++;
                }
            }
        }
        else if (stringEquals(cmd, "save"))
        {
            if (saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts))
                putNote("Saved to out/savegame.txt");
            else
            {
                putNote("Save failed. Use project root and mkdir out if needed.");
                badCommands++;
            }
        }
        else if (stringEquals(cmd, "load"))
        {
            if (loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts))
            {
                putNote("Loaded out/savegame.txt");
                acted = true;
            }
            else
            {
                putNote("Load failed.");
                badCommands++;
            }
        }
        else
        {
            putNote("Unknown command.");
            badCommands++;
        }

        if (acted && checkEndConditions(energy, time, objectives))
        {
            bool victory = objectives[OBJ_MISSION_WON];
            if (!victory)
            {
                objectives[OBJ_MISSION_FAILED] = true;
                if (energy <= 0)
                    putNote("Energy reached 0.");
                else
                    putNote("Time reached 0.");
            }
            endSession(score, energy, time, objectives, victory);
            return;
        }
    }
}

