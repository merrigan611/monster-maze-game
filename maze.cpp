//
//  maze.cpp
//  maze
//
//  Created by Jack Francis Merrigan on 12/10/26.
//

#include "maze.hpp"


Maze::Maze(int r, int c){
    rows = r;
    cols = c;
    rng.seed(std::random_device{}());
    
    for(int i= 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            passages[{i, j}] = {};
        }
    }
 generate();
}

std::vector<Cell> Maze::neighbors(const Cell& cell) const{
    static const int dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    std::vector<Cell> result;
    
    for(int i = 0; i < 4; i++){
            int k = cell.first + dirs[i][0];
            int e = cell.second + dirs[i][1];
            if(k >= 0 && k < rows && e >= 0 && e < cols){
                result.push_back({k, e});
            }
        }
    
    return result;
}

void Maze::generate(){
    std::set<Cell> visited;
    std::stack<Cell> pile;

    Cell start{0, 0};
    visited.insert(start);
    pile.push(start);

    while(!pile.empty()){
        Cell current = pile.top();

        std::vector<Cell> unvisited;
        std::vector<Cell> adj = neighbors(current);
        for(int i = 0; i < adj.size(); i++){
            if(!visited.count(adj[i])){
                unvisited.push_back(adj[i]);
            }
        }

        if(unvisited.empty()){
            pile.pop();
            continue;
        }

        std::uniform_int_distribution<size_t> pick(0, unvisited.size() - 1);
        Cell next = unvisited[pick(rng)];

        passages[current].insert(next);
        passages[next].insert(current);

        visited.insert(next);
        pile.push(next);
    }
}
bool Maze::canMove(const Cell& from, const Cell& to) const{
    auto it = passages.find(from);
    if(it == passages.end()){
        return false;
    }
    return it-> second.count(to) > 0;
}

void Maze::print() const{
    std::string out = "+";
    for(int j = 0; j < cols; j++){
        out += "--+";
    }
    out += "\n";

    for(int i = 0; i < rows; i++){
        std::string mid = "|";
        std::string bottom = "+";

        for(int j = 0; j < cols; j++){
            bool openRight = j < cols - 1 && canMove({i, j}, {i, j + 1});
            bool openDown = i < rows - 1 && canMove({i, j}, {i + 1, j});

            if(openRight){
                mid += "   ";
            }
            else{
                mid += "  |";
            }
            if(openDown){
                bottom += "  +";
            }
            else{
                bottom += "--+";
            }
        }
        out += mid + "\n" + bottom + "\n";
    }
    std::cout << out;
}
