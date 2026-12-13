//
//  monster game.hpp
//  monster game
//
//  Created by Jack Francis Merrigan on 12/12/26.
//

#ifndef monster_game_hpp
#define monster_game_hpp


#include <stdio.h>
#include "maze.hpp"
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <iostream>

struct item{
    std::string name;
    std::string ability;
    int range;
};

struct spells : item{
    int fpCost;
    int damageMin;
    int damageMax;
};

struct potionFp : item{
    int restoreFP;
};

struct potionHp : item{
    int restoreHP;
};

struct weapon : item{
    int minDmg;
    int maxDmg;
    int bonusFp;
};


struct Character {
    std::string name;
    int hp = 0;
    int maxHp = 0;
    int fp = 0;
    int maxFp = 0;
    int minDmg = 0;
    int maxDmg = 0;

    bool alive() const { return hp > 0; }
};

struct Monster : Character {
    char symbol = 'M';
    int xpReward = 0;
};

struct Player : Character {
    Cell pos{0, 0};
    weapon equipped;
    int potions = 2;
    int fpPotions = 1;
    int level = 1;
    int xp = 0;
};

class Game {

public:
    static const int kFloorCount = 3;

    Game();
    void run();

private:
    // setup
    void startFloor(int floor);
    void advanceFloor();
    void populate();
    Monster makeLowMonster();      // Zombie or Goblin
    Monster makeStrongMonster();   // Skeleton or Orc
    Monster makeBoss() const;      // boss for the current floor

    // display
    void printBoard() const;
    void printStatus() const;
    std::string cellText(const Cell& c) const;

    // gameplay
    bool tryMove(char dir);
    void usePotion();
    void useFpPotion();
    void chooseWeapon();       // pick a starting weapon
    void learnSpells();        // pick up this floor's spell book
    bool castSpell(const std::string& spellName, Monster& m);  // true = cast, false = not enough FP
    bool battle(Monster& m);   // true = monster defeated, false = player fled
    void monsterAttack(const Monster& m);
    void gainXp(int amount);
    void levelUp();
    int  randInt(int lo, int hi);

    
    int rows;
    int cols;
    Maze maze;
    Cell exitCell;
    int currentFloor;
    std::set<Cell> potionCells;
    std::set<Cell> fpPotionCells;
    Cell bookCell{-1, -1};     // where this floor's spell book lies
    bool bookTaken = false;

    Player player;
    std::vector<spells> spellBook;
    std::map<Cell, Monster> monsters;
    std::mt19937 rng;

    bool won = false;
    bool quit = false;
};


#endif /* monster_game_hpp */
