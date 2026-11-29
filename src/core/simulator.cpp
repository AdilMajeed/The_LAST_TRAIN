#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include<iostream>
using namespace std;

// Modular simulation loop using primitive variables

bool handleMoveCommand(int targetFloor, int targetRoom,int& currentFloor, int& currentRoom, int& energy, int& time, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int& emergencyTripsLeft, bool lift2Operational) {
 char connType = ' ';
 if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType)) {
  cout << "Movement to that area is not allowed from current position" << endl;
  return false;
 } 
 if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)) {
  cout << "Route is Blocked. Cannot traverse" << endl;
  return false;
 }
 int deltaE = COST_MOVE_ORDINARY_ENERGY;
 int deltaT = COST_MOVE_ORDINARY_TIME;
 if (connType == CONN_WINDOW) {
  deltaE = COST_MOVE_WINDOW_ENERGY;
  deltaT = COST_MOVE_WINDOW_TIME;
 }
 else if (connType == CONN_LIFT1 || connType == CONN_LIFT2) {
  deltaE = COST_MOVE_LIFT_ENERGY;
  deltaT = COST_MOVE_LIFT_TIME;
 }
 applyResourceDelta(energy, time, deltaE, deltaT);
 if (connType == CONN_LIFT2 && !lift2Operational) {
  emergencyTripsLeft--;
 }
 currentFloor = targetFloor;
 currentRoom = targetRoom;
 cout << "You moved to F" << currentFloor + 1 << "-R" << currentRoom + 1 << "." << endl;
 return true;
}     

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES]) {
 if (currentFloor < 0 || currentFloor >= NUM_FLOORS || currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR) {
  return false;
 }
 if (!hasItem(roomEntities[currentFloor][currentRoom], entityCount, itemSymbol)) {
  cout << "Item is not present in this room" << endl;
  return false;
 }
 bool consumable = (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_OBSERVATION_TOKEN);
 bool carryable = (itemSymbol == ENT_MASTER_KEY || itemSymbol == ENT_FUSE || itemSymbol == ENT_LIFT_PASS || itemSymbol == ENT_MEDICAL_KIT || itemSymbol == ENT_EMERGENCY_CARD || itemSymbol == ENT_CAT_CARRIER);
 if (!consumable && !carryable) {  
  cout << "You can't pick that up." << endl;
  return false;
 }
 if (carryable && !addItem(inventory, inventoryCount, itemSymbol)) {
  cout << "Your inventory is full" << endl;
  return false;
 }
 removeItem(roomEntities[currentFloor][currentRoom], entityCount, itemSymbol);
 applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
 if (itemSymbol == ENT_ENERGY_PACK) {
  applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
 }
 if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
  applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0); }
 if (itemSymbol == ENT_OBSERVATION_TOKEN) {
  applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN); }
 if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) {
  objectives[OBJ_MASTER_KEY] = true;
  applyScoreDelta(score, SCORE_KEY_COLLECT);
 }
 if (itemSymbol == ENT_FUSE) {
  objectives[OBJ_FUSE_COLLECTED] = true;
 }
 if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) {
  objectives[OBJ_LIFT_PASS]= true;
  applyScoreDelta(score, SCORE_LIFT_PASS);
 }
 if (itemSymbol == ENT_CAT_CARRIER) {
  objectives[OBJ_CAT_CARRIER] = true;
 }
 cout << "An Item was Collected" << endl;
 return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount, bool objectives[NUM_OBJECTIVES], int& score) {
 if (currentFloor < 0 || currentFloor >= NUM_FLOORS || currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR) {
  cout << "Out of bounds" << endl;
  return false;
 }
 applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
 bool found = false;
 for (int i = 0; i < entityCount; i++) {
  char c = roomEntities[currentFloor][currentRoom][i];
  if (c == ENT_CLUE_4) {
   cout << "You found a clue: the digit 4." << endl;
   found = true;
   if (!objectives[OBJ_CLUE_4]) {
    objectives[OBJ_CLUE_4] = true;
    applyScoreDelta(score, SCORE_CLUE_FOUND);
   }
  }
  if (c == ENT_CLUE_2) {
   cout << "You find a clue: the digit 2." << endl;
   found = true;
   if(!objectives[OBJ_CLUE_2]) {
    objectives[OBJ_CLUE_2] = true;
    applyScoreDelta(score, SCORE_CLUE_FOUND);
   }
  }
  if (c == ENT_CLUE_7) {
   cout << "You find a clue: the digit 7." << endl;
   found = true;
   if(!objectives[OBJ_CLUE_7]) {
    objectives[OBJ_CLUE_7] = true;
    applyScoreDelta(score, SCORE_CLUE_FOUND);  
   }
  }
 } 
 if(!found) {
   cout << "Nothing was found upon inspection" << endl;
 }
 return true;
}
 
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES]) {
 if (currentFloor < 0 || currentFloor >= NUM_FLOORS || currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR) { 
  cout << "Out of Bounds" << endl;
  return false;
 }
 if(!hasItem(inventory, inventoryCount, itemSymbol)) {
  cout << "Desired item is not present in your inventory" << endl;
  return false;
 }
 if (itemSymbol == ENT_MEDICAL_KIT) {
  if (currentFloor != 3 || currentRoom != 0) {
   cout << "Cannot be applied. No one needs treatment here" << endl;
   return false;
  }
  if (objectives[OBJ_PASSENGER_RESCUED]) {
   cout << "Already rescued. Passenger is fine" << endl;
   return false;
  }
  applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
  objectives[OBJ_PASSENGER_RESCUED] = true;
  applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
  cout << "Passenger was treated and Rescued" << endl;
  return true;
 }
 if (itemSymbol == ENT_CAT_CARRIER) {
  if (currentFloor != 2 || currentRoom != 2) {
   cout << "Cannot be applied. No cat here" << endl;
   return false;
  }
  if (objectives[OBJ_CAT_SECURED]) {
   cout << "Cat is already secured." << endl;
   return false;
  }
  applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
  objectives[OBJ_CAT_SECURED] = true;
  applyScoreDelta(score, SCORE_SECURE_CAT);
  cout << "The cat is secured" << endl;
  return true;
 }        
 if (itemSymbol == ENT_FUSE) {
  if (currentFloor != 2 || currentRoom != 3) {
   cout << "Cannot be applied. No fuse box here" << endl;
   return false;
  }
  if (objectives[OBJ_FUSE_INSTALLED]) {
   cout << "Fuse has already been installed" << endl;
   return false;
  }
  applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
  objectives[OBJ_FUSE_INSTALLED] = true;
  applyScoreDelta(score, SCORE_INSTALL_FUSE);
  removeItem(inventory, inventoryCount, ENT_FUSE);
  cout << "Fuse has been installed" << endl;
  return true;
 }
 cout << "The item cannot be used here" << endl;
 return false;
}         

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount) {
 if (currentFloor != 4 || currentRoom != 0) {
  cout << "Cabinet is not present here." << endl;
  return false;
 }
 if (objectives[OBJ_CABINET_UNLOCKED]) {
  cout << "Cabinet was already opened" << endl;
  return false;
 }
 if (!(objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7])) {
  cout << "Find out the code first. Check rooms" << endl;
  return false;
 }
 if (!stringEquals(code, "427")) {
  cout << "Code is incorrect" << endl;
  return false;
 }
 objectives[OBJ_CABINET_UNLOCKED] = true;
 applyScoreDelta(score, SCORE_CABINET_UNLOCK);
 objectives[OBJ_TRAIN_KEY] = true;
 applyScoreDelta(score, SCORE_TRAIN_KEY);
 removeItem(roomEntities[currentFloor][currentRoom], entityCount, ENT_CABINET_TRAIN_KEY);
 cout << "Cabinet is opened. Train Key obtained" << endl;
 return true;
}    

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
 if (objectives[OBJ_MISSION_WON] == true) {
  return true;
 }
 if (energy <= 0 || time <= 0 ) {
  return true;
 }
 return false;
}
   
static bool commandInts(const char* s, int& a, int& b) {
 int i = 0;
 while (s[i] == ' ') {
  i++;
 }
 if (s[i] < '0' || s[i] > '9') {
  return false;
 }
 a = s[i] - '0';
 i++;
 if (s[i] != ' ') {
  return false; 
 }
 while (s[i] == ' ') {
  i++; 
 }
 if (s[i] < '0' || s[i] > '9') {
  return false; 
 }
 b = s[i] - '0';
 i++;
 while (s[i] == ' ') {
  i++;
 }
 return s[i] == '\0';
}

static bool boardCommand(int currentFloor, int currentRoom, int& energy, int& time, int& score, bool objectives[NUM_OBJECTIVES]) {
 if (currentFloor != 4 || currentRoom != 1) { 
  cout << "Train Boarding Platform is at F5-R2. You should be present there" << endl;
  return false;
 }
 if(!objectives[OBJ_TRAIN_KEY]) {
  cout << "You need the Train Key first" << endl;
  return false;
 }
 if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
  cout << "You have to take the passenger and cat with you" << endl;
  return false;
 }
 applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
 objectives[OBJ_TRAIN_PREPARED] = true;
 applyScoreDelta(score, SCORE_PREPARE_TRAIN);
 objectives[OBJ_MISSION_WON] = true;
 applyScoreDelta(score, SCORE_MISSION_VICTORY);
 cout << "Train Preparation complete. Everyone boarded safely with you" << endl;
 return true;
}        
    

void runSimulation (int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])  {
 char line[MAX_LINE_LEN];
 bool running = true;
 while (running) {
  bool lift2Operational = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
  objectives[OBJ_LIFT2_ACTIVE] = lift2Operational;
  
  cout << endl << "F" << playerFloor + 1 << "-R" << playerRoom + 1 << " Energy: " << energy << " Time: " << time << " Score: " << score << endl;
  cout << "Enter Command: ";
  if (!cin.getline(line, MAX_LINE_LEN)) { 
   break;
  }
  trimWhitespace(line);
  char cmd[MAX_NAME_LEN];
  int i = 0;
  while (line[i] != '\0' && line[i] != ' ' && i < MAX_NAME_LEN - 1) {
   cmd[i] = line[i];
   i++;
  }
  cmd[i] = '\0';
  while (line[i] == ' ') {
   i++;
  }
  const char* arg = line + i;
  
  if (stringEquals(cmd, "quit")) {
   running = false; 
  }
  else if (stringEquals(cmd, "inspect")) {
   handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, entityCounts[playerFloor][playerRoom], objectives, score);
  }
  else if (stringEquals(cmd, "move")) {
   int fl = 0, rm = 0;
   if (!commandInts(arg, fl, rm)) {
    cout << "Usage: move Floor Room (e.g: move 1 2)" << endl; 
   }
   else {
    handleMoveCommand(fl - 1, rm - 1, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
  }
 } 
  else if (stringEquals(cmd, "collect")) {
   if (arg[0] == '\0' || arg[1] != '\0') {
    cout << "Usage: collect SYMBOL (e.g: collect %)" << endl;
   }
   else {
    handleCollectCommand(arg[0], playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[playerFloor][playerRoom], inventory, inventoryCount, objectives);
   }
  } 
  else if (stringEquals(cmd, "use")) {
   if (arg[0] == '\0' || arg[1] != '\0') {
    cout << "Usage: use SYMBOL (e.g: use *)" << endl;
   }
   else {
    handleUseCommand(arg[0], playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);    
   }
  } 
  else if (stringEquals(cmd, "unlock")) {
   handleUnlockCabinetCommand(arg, playerFloor, playerRoom, objectives, score, roomEntities, entityCounts[playerFloor][playerRoom]);
  }
  else if (stringEquals(cmd, "board")) {
   boardCommand(playerFloor, playerRoom, energy, time, score, objectives);
  }       
  else if (stringEquals(cmd, "help")) {
   cout << "Commands: move F R, inspect, collect A, use A, unlock CODE, board, save, quit" << endl;
  }
  else {
   cout << "Undefined command. Enter help." << endl;
  }
  if (checkEndConditions(energy, time, objectives)) {
   running = false;
   if (objectives[OBJ_MISSION_WON]) {
    cout << "Mission Complete. Final score: " << score << endl;
   }
   else {
    objectives[OBJ_MISSION_FAILED] = true;
    cout << "Mission Failed. You ran out of energy or Time" << endl;
   }  
  }
 }
}   
        
   
   
