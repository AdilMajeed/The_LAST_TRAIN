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




