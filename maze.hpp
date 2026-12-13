//
//  maze.hpp
//  maze
//
//  Created by Jack Francis Merrigan on 12/10/26.
//

#ifndef maze_hpp
#define maze_hpp

#include <stdio.h>
#include <map>
#include <random>
#include <set>
#include <utility>
#include <vector>
#include <stack>
#include <iostream>


using Cell = std::pair<int, int>;

class Maze {
    
public:
   
    Maze(int r, int c);
    bool canMove(const Cell& from, const Cell& to) const;
    void print() const;

private:
    
   
    std::vector<Cell> neighbors(const Cell& cell) const;
    void generate();
    
    std::map<Cell, std::set<Cell>> passages;
    std::mt19937 rng;
    int rows;
    int cols;

};
#endif /* maze_hpp */
