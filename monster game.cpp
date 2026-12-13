//
//  monster game.cpp
//  monster game
//
//  Created by Jack Francis Merrigan on 12/12/26.
//

#include "monster game.hpp"

#include "monster game.hpp"

struct FloorConfig {
    int rows;
    int cols;
    int lowMonsters;
    int strongMonsters;
    const char* bossName;
    int bossHp;
    int bossMin;
    int bossMax;
    int bossXp;
};
const FloorConfig kFloors[Game::kFloorCount] = {
    //  rows cols  low strong  name       hp    min max xp
    {    6,   8,   4,  2,    "Fire Snake", 40,  4,  8,  60 },
    {    9,  12,  10,  3,    "Shinx",    55,  5, 10,  90 },
    {   12,  16,  18,  4,    "Hydra",  80,  7, 13, 150 },
};


spells makeSpell(std::string name, std::string ability, int range,
                 int cost, int dmgMin, int dmgMax){
    spells s;
    s.name = name;
    s.ability = ability;
    s.range = range;
    s.fpCost = cost;
    s.damageMin = dmgMin;
    s.damageMax = dmgMax;
    return s;
}

weapon makeWeapon(std::string name, std::string ability, int range,
                  int dmgMin, int dmgMax, int bonusFp){
    weapon w;
    w.name = name;
    w.ability = ability;
    w.range = range;
    w.minDmg = dmgMin;
    w.maxDmg = dmgMax;
    w.bonusFp = bonusFp;
    return w;
}

const char* kBookNames[Game::kFloorCount] = {
    "Apprentice's Spellbook",
    "Adept's Spellbook",
    "Master's Spellbook"
};

// the three spells taught by the spell book on each floor
std::vector<spells> floorSpells(int floor){
    std::vector<spells> list;
    if(floor == 0){
        list.push_back(makeSpell("Fire Bolt",    "A quick, cheap burst of flame",  1,  3,  5,  9));
        list.push_back(makeSpell("Ice Shard",    "A spear of freezing ice",        1,  5,  9, 13));
        list.push_back(makeSpell("Gust",         "A slicing blade of wind",        1,  7, 12, 16));
    }
    else if(floor == 1){
        list.push_back(makeSpell("Lightning",    "A crackling bolt from above",    1,  6, 12, 18));
        list.push_back(makeSpell("Poison Dart",  "A venomous barb",                1,  8, 16, 22));
        list.push_back(makeSpell("Earthquake",   "The ground splits open",         1, 11, 22, 28));
    }
    else{
        list.push_back(makeSpell("Inferno",      "A roaring wall of fire",         1, 10, 24, 32));
        list.push_back(makeSpell("Meteor",       "A huge rock crashes down",       1, 14, 32, 42));
        list.push_back(makeSpell("Void Blast",   "Raw destruction from nowhere",   1, 18, 42, 55));
    }
    return list;
}
Game::Game() : maze(kFloors[0].rows, kFloors[0].cols){
    rows = kFloors[0].rows;
    cols = kFloors[0].cols;
    exitCell = {rows - 1, cols - 1};
    currentFloor = 0;
    rng.seed(std::random_device{}());

    player.name = "Hero";
    player.hp = 40;
    player.fp = 50;
    player.maxFp = 50;
    player.maxHp = 40;
    player.minDmg = 3;
    player.maxDmg = 7;
    player.level = 1;

    startFloor(0);
}

void Game::chooseWeapon(){
    std::vector<weapon> choices;
    choices.push_back(makeWeapon("Sword", "Reliable and balanced", 1, 4, 7, 0));
    choices.push_back(makeWeapon("Battle Axe", "Wild swings: hits hard or barely at all", 1, 2, 10, 0));
    choices.push_back(makeWeapon("Staff", "Weak in melee, but channels more magic", 1, 1, 4, 15));

    std::cout << "Choose your starting weapon:\n";
    for(size_t i = 0; i < choices.size(); i++){
        std::cout << "  " << i + 1 << ") " << choices[i].name
                  << " (" << choices[i].minDmg << "-" << choices[i].maxDmg << " dmg";
        if(choices[i].bonusFp > 0){
            std::cout << ", +" << choices[i].bonusFp << " FP";
        }
        std::cout << ") - " << choices[i].ability << "\n";
    }

    while(true){
        std::cout << "Weapon number: ";
        std::string line;
        if(!std::getline(std::cin, line)){
            quit = true;
            return;
        }
        if(line.empty()){
            continue;
        }

        int n = line[0] - '0';
        if(n < 1 || n > (int)choices.size()){
            std::cout << "Pick a number from 1 to " << choices.size() << ".\n";
            continue;
        }

        player.equipped = choices[n - 1];
        player.minDmg = choices[n - 1].minDmg;
        player.maxDmg = choices[n - 1].maxDmg;
        player.maxFp += choices[n - 1].bonusFp;
        player.fp += choices[n - 1].bonusFp;
        std::cout << "You take the " << choices[n - 1].name << ".\n\n";
        return;
    }
}

int Game::randInt(int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(rng);
}



// ---------------------------------------------------------------- setup

void Game::startFloor(int floor) {
    currentFloor = floor;
    const FloorConfig& cfg = kFloors[floor];
    
    rows = cfg.rows;
    cols = cfg.cols;
    maze = Maze(rows,cols);
    
    exitCell = {rows - 1, cols - 1};
    player.pos = {0, 0};
    
    monsters.clear();
    potionCells.clear();
    fpPotionCells.clear();
    bookTaken = false;
    populate();
    
}

void Game::advanceFloor() {
    std::cout << "\n*** The " << kFloors[currentFloor].bossName
    << " falls! You descend to floor " << currentFloor + 2
    << " of " << kFloorCount << ". ***\n";
    
    int beforeHp = player.hp;
    int beforeFp = player.fp;
    
    player.hp = std::min(player.maxHp, player.hp + player.maxHp / 2);
    player.fp = std::min(player.maxFp, player.fp + player.maxFp / 2);
    player.potions++;
    
    std::cout << "You rest and recover " << (player.hp - beforeHp) << " HP and "
    << (player.fp - beforeFp) << " FP, and find a potion in the stairwell.\n\n";
    
    startFloor(currentFloor + 1);
    
}

Monster Game::makeLowMonster() {
    Monster m;
    if (randInt(0, 1) == 0) {
        m.name = "Zombie"; m.symbol = 'Z'; m.hp = 8;  m.minDmg = 1; m.maxDmg = 3; m.xpReward = 6;
    } else {
        m.name = "Goblin"; m.symbol = 'G'; m.hp = 14; m.minDmg = 2; m.maxDmg = 5; m.xpReward = 10;
    }
    m.maxHp = m.hp;
    
    return m;
}

Monster Game::makeStrongMonster(){
    Monster m;
    if(randInt(0, 1) == 0){
        m.name = "Skeleton"; m.symbol = 'S'; m.hp = 20; m.minDmg = 3; m.maxDmg = 6; m.xpReward = 15;
    }
    else{
        m.name = "Orc"; m.symbol = 'O'; m.hp = 28; m.minDmg = 4; m.maxDmg = 8; m.xpReward = 25;
    }
    m.maxHp = m.hp;
    return m;
}

Monster Game::makeBoss() const {
    const FloorConfig& cfg = kFloors[currentFloor];
    Monster m;
    m.name = cfg.bossName;
    m.symbol = 'B';
    m.hp = cfg.bossHp;
    m.maxHp = cfg.bossHp;
    m.minDmg = cfg.bossMin;
    m.maxDmg = cfg.bossMax;
    m.xpReward = cfg.bossXp;
    return m;
}

void Game::populate() {
    const FloorConfig& cfg = kFloors[currentFloor];
    std::vector<Cell> free;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            Cell c{i, j};
            if (c != player.pos && c != exitCell) {
                free.push_back(c);
            }
        }
    }
    std::shuffle(free.begin(), free.end(), rng);
    
    size_t idx = 0;
    for (int i = 0; i < cfg.lowMonsters && idx < free.size(); i++, idx++) {
        monsters[free[idx]] = makeLowMonster();
    }
    for (int i = 0; i < cfg.strongMonsters && idx < free.size(); i++, idx++) {
        monsters[free[idx]] = makeStrongMonster();
    }
    
    int potionCount = std::max(2, (cfg.lowMonsters + cfg.strongMonsters) / 3);
    for (int i = 0; i < potionCount && idx < free.size(); i++, idx++) {
        potionCells.insert(free[idx]);
    }

    int fpPotionCount = std::max(1, potionCount / 2);
    for(int i = 0; i < fpPotionCount && idx < free.size(); i++, idx++){
        fpPotionCells.insert(free[idx]);
    }
    
    // one spell book somewhere on the floor, never behind the exit
    std::set<Cell> reachable;
    std::stack<Cell> pile;
    pile.push(player.pos);
    reachable.insert(player.pos);
    while(!pile.empty()){
        Cell current = pile.top();
        pile.pop();
        if(current == exitCell){
            continue;
        }
        int dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
        for(int i = 0; i < 4; i++){
            Cell next = {current.first + dirs[i][0], current.second + dirs[i][1]};
            if(maze.canMove(current, next) && !reachable.count(next)){
                reachable.insert(next);
                pile.push(next);
            }
        }
    }

    bookCell = {-1, -1};
    for(size_t i = idx; i < free.size(); i++){
        if(reachable.count(free[i])){
            bookCell = free[i];
            break;
        }
    }
    
    // The boss guards the exit.
    monsters[exitCell] = makeBoss();
}

  // -------------------------------------------------------------- displa}


std::string Game::cellText(const Cell& c) const {
    if (c == player.pos) return "@ ";

    auto it = monsters.find(c);
    if (it != monsters.end()) return std::string(1, it->second.symbol) + " ";

    if (potionCells.count(c)) return "! ";
    if(fpPotionCells.count(c)) return "* ";
    if (!bookTaken && c == bookCell) return "? ";
    return "  ";
}

// Same layout as Maze::print(), but with each cell's contents drawn in.
void Game::printBoard() const {
    std::string out = "+";
    for (int j = 0; j < cols; j++) {
        out += "--+";
    }
    out += "\n";

    for (int i = 0; i < rows; i++) {
        std::string mid = "|";
        std::string bottom = "+";

        for (int j = 0; j < cols; j++) {
            bool openRight = j < cols - 1 && maze.canMove({i, j}, {i, j + 1});
            bool openDown  = i < rows - 1 && maze.canMove({i, j}, {i + 1, j});

            mid += cellText({i, j});
            mid += openRight ? " " : "|";
            bottom += openDown ? "  +" : "--+";
        }
        out += mid + "\n" + bottom + "\n";
    }
    std::cout << out;
}

void Game::printStatus() const {
    std::cout << "Floor " << currentFloor + 1 << "/" << kFloorCount
              << " - boss: " << kFloors[currentFloor].bossName << "\n"
              << player.name << "  HP " << player.hp << "/" << player.maxHp
              << "  FP " << player.fp << "/" << player.maxFp
              << "  Lv " << player.level
              << "  XP " << player.xp << "/" << player.level * 20
              << "  Potions " << player.potions
              << "  FP Potions " << player.fpPotions
              << "  Spells " << spellBook.size() << "\n"
              << "@ you   ! hp potion   * fp potion   ? spell book   Z G S O monsters   B boss (guards the exit)\n";
}
void Game::levelUp() {
    player.xp = 0;
    player.level++;
    player.maxHp += 10;
    player.maxFp += 5;
    player.hp = std::min(player.maxHp, player.hp + 15);
    player.fp = std::min(player.maxFp, player.fp + 5);
    player.minDmg += 1;
    player.maxDmg += 1;
    std::cout << "*** LEVEL UP! You are now level " << player.level
              << ". Max HP +10, Max FP +5, damage +1. ***\n";
}

void Game::gainXp(int amount) {
    player.xp += amount;
    std::cout << "You gain " << amount << " XP.\n";

    while (player.xp >= player.level * 20) {
        levelUp();
    }
}

void Game::monsterAttack(const Monster& m) {
    int dmg = randInt(m.minDmg, m.maxDmg);
    player.hp -= dmg;
    std::cout << "The " << m.name << " hits you for " << dmg << " damage.\n";
}

void Game::usePotion() {
    if (player.potions <= 0) {
        std::cout << "You have no potions.\n";
        return;
    }
    if (player.hp == player.maxHp) {
        std::cout << "You're already at full health.\n";
        return;
    }
    player.potions--;
    int before = player.hp;
    player.hp = std::min(player.maxHp, player.hp + 15);
    std::cout << "You drink a potion and recover " << (player.hp - before) << " HP.\n";
}

void Game::useFpPotion(){
    if(player.fpPotions <= 0){
        std::cout << "You have no FP potions.\n";
        return;
    }
    if(player.fp == player.maxFp){
        std::cout << "You're already at full FP.\n";
        return;
    }
    player.fpPotions--;
    int before = player.fp;
    player.fp = std::min(player.maxFp, player.fp + 20);
    std::cout << "You drink an FP potion and recover " << (player.fp - before) << " FP.\n";
}

bool Game::castSpell(const std::string& spellName, Monster& m) {
    for (int i = 0; i < static_cast<int>(spellBook.size()); i++) {
        if (spellBook[i].name != spellName) continue;

        const spells& s = spellBook[i];
        if (player.fp < s.fpCost) {
            std::cout << "Not enough FP for " << s.name << " (needs " << s.fpCost << ").\n";
            return false;
        }

        player.fp -= s.fpCost;
        int dmg = randInt(s.damageMin, s.damageMax) + player.level;   // spells grow with your level
        m.hp -= dmg;
        std::cout << "You cast " << s.name << " on the " << m.name
                  << " for " << dmg << " damage.\n";
        return true;
    }

    std::cout << "You don't know a spell called " << spellName << ".\n";
    return false;
}

bool Game::battle(Monster& m) {
    if (m.symbol == 'B') {
        std::cout << "\n=== The guardian of this floor, the " << m.name << ", blocks your way! ===\n";
    } else {
        std::cout << "\n=== A wild " << m.name << " appears! ===\n";
    }

    while (player.alive() && m.alive()) {
        std::cout << "\n" << player.name << " HP " << player.hp << "/" << player.maxHp
                  << "  FP " << player.fp << "/" << player.maxFp
                  << "   vs   " << m.name << " HP " << m.hp << "/" << m.maxHp << "\n"
                  << "(a)ttack  (s)pell  (h)eal  (f)p potion  (r)un: ";

        std::string line;
        if (!std::getline(std::cin, line)) {
            quit = true;
            return false;
        }
        if (line.empty()) continue;

        char choice = static_cast<char>(std::tolower(static_cast<unsigned char>(line[0])));

        if (choice == 'a') {
            int dmg = randInt(player.minDmg, player.maxDmg);
            m.hp -= dmg;
            std::cout << "You hit the " << m.name << " for " << dmg << " damage.\n";
            if (!m.alive()) break;
            monsterAttack(m);
        }
        else if (choice == 's') {
            if (spellBook.empty()) {
                std::cout << "You don't know any spells yet. Find a spell book in the maze!\n";
                continue;
            }
            for (int i = 0; i < static_cast<int>(spellBook.size()); i++) {
                std::cout << "  " << i + 1 << ") " << spellBook[i].name
                          << "  (" << spellBook[i].fpCost << " FP, "
                          << spellBook[i].damageMin << "-" << spellBook[i].damageMax
                          << " dmg) - " << spellBook[i].ability << "\n";
            }
            std::cout << "Spell number (0 to cancel): ";

            std::string pick;
            if (!std::getline(std::cin, pick)) {
                quit = true;
                return false;
            }
            if (pick.empty()) continue;

            int n = pick[0] - '0';
            if (n < 1 || n > static_cast<int>(spellBook.size())) continue;   // cancel: no turn used

            if (!castSpell(spellBook[n - 1].name, m)) continue;              // not enough FP: no turn used
            if (!m.alive()) break;
            monsterAttack(m);
        }
        else if (choice == 'h') {
            if (player.potions <= 0 || player.hp == player.maxHp) {
                usePotion();            // prints why it didn't work; no turn used
                continue;
            }
            usePotion();
            monsterAttack(m);
        }
        else if(choice == 'f'){
            if(player.fpPotions <= 0 || player.fp == player.maxFp){
                useFpPotion();          // prints why it didn't work; no turn used
                continue;
            }
            useFpPotion();
            monsterAttack(m);
        }
        else if (choice == 'r') {
            if (randInt(1, 100) <= 50) {
                std::cout << "You escape!\n";
                return false;
            }
            std::cout << "You couldn't get away!\n";
            monsterAttack(m);
        }
        else {
            std::cout << "Choose a, s, h, f, or r.\n";
        }
    }

    if (!player.alive()) return false;

    std::cout << "\nYou defeated the " << m.name << "!\n";
    gainXp(m.xpReward);
    return true;
}

void Game::learnSpells() {
    bookTaken = true;
    std::cout << "You found the " << kBookNames[currentFloor] << "!\n";

    std::vector<spells> newSpells = floorSpells(currentFloor);
    for (int i = 0; i < static_cast<int>(newSpells.size()); i++) {
        spellBook.push_back(newSpells[i]);
        std::cout << "  You learned " << newSpells[i].name
                  << " (" << newSpells[i].fpCost << " FP, "
                  << newSpells[i].damageMin << "-" << newSpells[i].damageMax << " dmg)\n";
    }
}

bool Game::tryMove(char dir) {
    Cell target = player.pos;
    switch (dir) {
        case 'w': target.first--;  break;
        case 's': target.first++;  break;
        case 'a': target.second--; break;
        case 'd': target.second++; break;
        default:
            std::cout << "Use w/a/s/d to move.\n";
            return false;
    }

    if (!maze.canMove(player.pos, target)) {
        std::cout << "There's a wall in the way.\n";
        return false;
    }

    Cell previous = player.pos;
    player.pos = target;

    // walking slowly restores a little FP
    if (player.fp < player.maxFp) {
        player.fp++;
    }

    auto it = monsters.find(player.pos);
    if (it != monsters.end()) {
        bool defeated = battle(it->second);
        if (defeated) {
            monsters.erase(it);
        }
        else if (player.alive()) {
            player.pos = previous;      // fled (or quit): step back
            return true;
        }
    }

    if (player.alive() && potionCells.erase(player.pos)) {
        player.potions++;
        std::cout << "You found a potion!\n";
    }

    if(player.alive() && fpPotionCells.erase(player.pos)){
        player.fpPotions++;
        std::cout << "You found an FP potion!\n";
    }

    if (player.alive() && !bookTaken && player.pos == bookCell) {
        learnSpells();
    }

    if (player.alive() && player.pos == exitCell) {
        if (currentFloor + 1 >= kFloorCount) {
            won = true;
        } else {
            advanceFloor();
        }
    }
    return true;
}

void Game::run() {
    std::cout << "=== MAZE OF MONSTERS ===\n"
              << "Descend through " << kFloorCount << " floors. On each one, reach the exit in the\n"
              << "bottom-right corner. A boss guards every exit.\n\n";

    chooseWeapon();

    while (player.alive() && !won && !quit) {
        printBoard();
        printStatus();
        std::cout << "Move (w/a/s/d), p = hp potion, f = fp potion, q = quit: ";

        std::string line;
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;

        char c = static_cast<char>(std::tolower(static_cast<unsigned char>(line[0])));
        std::cout << "\n";

        if (c == 'q') {
            std::cout << "You abandon the maze.\n";
            return;
        }
        else if (c == 'p') {
            usePotion();
        }
        else if(c == 'f'){
            useFpPotion();
        }
        else {
            tryMove(c);
        }
    }

    if (won) {
        std::cout << "\n*** You slew the " << kFloors[kFloorCount - 1].bossName
                  << " and conquered all " << kFloorCount << " floors. YOU WIN! ***\n";
    }
    else if (!player.alive()) {
        std::cout << "\n*** You have fallen on floor " << currentFloor + 1
                  << ". GAME OVER. ***\n";
    }
}
