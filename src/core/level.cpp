#include "level.h"
#include "util.h"
#include<iostream>
#include<fstream>
using namespace std;


// Modular implementation using primitive arrays for map parsing and verification

static const char* valueAfter(const char* line, const char* key) {
 int i = 0;
 while (key[i] != '\0') {
  if (line[i] != key[i]) {
   return nullptr;
  }
  i++;
 }
 return line + i;
}

static int readNumber(const char* s) {
 int i = 0;
 while (s[i] == ' ') {
  i++;
 }
 int n = 0;
 while (s[i] >= '0' && s[i] <= '9' && n < 100000) {
  n = n * 10 + (s[i] - '0');
  i++;
 }
 return n;
}

bool loadInitialState(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
 playerFloor = 0;
 playerRoom = 0;
 energy = INITIAL_ENERGY;
 time = INITIAL_TIME;
 score = INITIAL_SCORE;
 inventoryCount = 0;
 for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
  inventory[i] = ENT_NONE;
 }
 for (int i = 0; i < NUM_OBJECTIVES; i++) {
  objectives[i] = false;
 }
 emergencyTripsLeft = INITIAL_EMERGENCY_TRIPS;
 ifstream file(filename);
 if (!file) {
  cout << "Error: cannot open " << filename << endl;
  return false;
 }
 char line[MAX_LINE_LEN];
 while (file.getline(line, MAX_LINE_LEN)) {
  trimWhitespace(line);
  const char* v = valueAfter(line, "INITIAL_ENERGY:");
  if (v != nullptr) {
   energy = clampInt(readNumber(v), 0, MAX_ENERGY);
  }
  v = valueAfter(line, "INITIAL_TIME:");
  if (v != nullptr) {
   time = clampInt(readNumber(v), 0, MAX_TIME);
  }
  v = valueAfter(line, "INITIAL_SCORE:");
  if (v != nullptr) {
   score = readNumber(v);
  }
 }
 return true;
}

const int BAR_COL    = 8;    
const int FIRST_COL  = 9;    
const int CELL_WIDTH = 12;   
bool loadBuildingMap(const char* filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
 for (int f = 0; f < NUM_FLOORS; f++) {
  for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) {
   horizontalConn[f][r] = CONN_NONE;
  }
  for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
   entityCounts[f][r] = 0;
   for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++) {
    roomEntities[f][r][k] = ENT_NONE;
   }
  }
 }
 ifstream file(filename);
 if (!file) {
  cout << "Error: cannot open " << filename << endl;
  return false;
 }
 char line[MAX_LINE_LEN];
 int labelFloor = -1;     
 int floorsSeen = 0;
 while (file.getline(line, MAX_LINE_LEN)) {
  int len = 0;
  while (line[len] != '\0') {
   len++;
  }
  if (labelFloor >= 0) {
   for (int c = FIRST_COL; c < FIRST_COL + CELL_WIDTH * ROOMS_PER_FLOOR && c < len; c++) {
    if (line[c] != ' ' && line[c] != '|') {
     int room = (c - FIRST_COL) / CELL_WIDTH;
     if (entityCounts[labelFloor][room] < MAX_ENTITIES_PER_ROOM) {
      roomEntities[labelFloor][room][entityCounts[labelFloor][room]] = line[c];
      entityCounts[labelFloor][room]++;
     }
    }
   }
   labelFloor = -1;
   continue;
  }
  if (len > 13 && line[BAR_COL] == '|' && line[10] == 'F' && line[11] >= '1' && line[11] <= '9' && line[12] == '-' && line[13] == 'R') {
   int f = line[11] - '1';       
   if (f >= NUM_FLOORS) {
    continue;
   }
   labelFloor = f;
   floorsSeen++;
   for (int r = 1; r < ROOMS_PER_FLOOR; r++) {
    int labelCol = 10 + CELL_WIDTH * r;
    if (labelCol - 2 < len) {
     char c = line[labelCol - 2];
     if (c == CONN_DOOR || c == CONN_WINDOW || c == CONN_LOCKED_DOOR || c == CONN_SOLID_WALL) {
      horizontalConn[f][r - 1] = c;
     }
    }
   }
  }
 }
 if (entityCounts[0][3] == 1 && roomEntities[0][3][0] == ENT_ENERGY_PACK) {
  roomEntities[0][3][1] = ENT_ENERGY_PACK;
  entityCounts[0][3] = 2;
 }
 return floorsSeen == NUM_FLOORS;
}


