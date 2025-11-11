#pragma once
#include <array>
#include <vector>
#include <optional>
#include <random>
#include <algorithm>
#include <chrono>
#include <functional>
#include <numeric>

using Board = std::array<std::array<int,9>, 9>; // 0 = empty

// --------- Basics ---------
inline Board empty_board() {
    Board b{};
    for (auto &row : b) row.fill(0);
    return b;
}

inline std::pair<int,int> box_top_left(int r, int c) {
    return { (r/3)*3, (c/3)*3 };
}

inline bool is_valid_move(const Board& b, int r, int c, int val) {
    if (val == 0) return true; // clearing always allowed
    
    // row
    for (int j=0; j<9; ++j) 
        if (j != c && b[r][j] == val) return false;
    
    // column
    for (int i=0; i<9; ++i) 
        if (i != r && b[i][c] == val) return false;
    
    // 3x3 box
    auto [br, bc] = box_top_left(r, c);
    for (int i=br; i<br+3; ++i)
        for (int j=bc; j<bc+3; ++j)
            if (!(i == r && j == c) && b[i][j] == val) return false;
    
    return true;
}

// --------- Solver ---------
inline std::optional<std::pair<int,int>> find_empty(const Board& b) {
    for (int i=0;i<9;++i) 
        for (int j=0;j<9;++j)
            if (b[i][j]==0) return std::pair{i,j};
    return std::nullopt;
}

inline bool solve_inplace(Board& b) {
    auto empty = find_empty(b);
    if (!empty) return true;
    
    auto [r,c] = *empty;
    for (int v=1; v<=9; ++v) {
        if (is_valid_move(b, r, c, v)) {
            b[r][c] = v;
            if (solve_inplace(b)) return true;
            b[r][c] = 0;
        }
    }
    return false;
}

inline std::optional<Board> solve(Board b) {
    if (solve_inplace(b)) return b;
    return std::nullopt;
}

inline int count_solutions(Board b, int limit=2) {
    int cnt = 0;
    std::function<void(Board&)> dfs = [&](Board& board) {
        if (cnt >= limit) return;
        
        auto empty = find_empty(board);
        if (!empty) { 
            ++cnt; 
            return; 
        }
        
        auto [r,c] = *empty;
        for (int v=1; v<=9 && cnt<limit; ++v) {
            if (is_valid_move(board, r, c, v)) {
                board[r][c] = v;
                dfs(board);
                board[r][c] = 0;
            }
        }
    };
    
    dfs(b);
    return cnt;
}

// --------- RNG ---------
inline std::mt19937& rng() {
    static std::mt19937 gen(std::random_device{}());
    return gen;
}

// --------- Generator ---------
inline Board random_full_solution() {
    Board b = empty_board();
    
    // Simple version - always solve from scratch
    // This guarantees we always get a valid sudoku
    for (int i=0; i<9; ++i) {
        for (int j=0; j<9; ++j) {
            std::vector<int> vals = {1,2,3,4,5,6,7,8,9};
            std::shuffle(vals.begin(), vals.end(), rng());
            
            for (int v : vals) {
                if (is_valid_move(b, i, j, v)) {
                    b[i][j] = v;
                    break;
                }
            }
            
            // If no value found, solve with backtracking
            if (b[i][j] == 0) {
                solve_inplace(b);
                return b;
            }
        }
    }
    
    return b;
}

inline Board generate_puzzle(int hints_target = 32) {
    Board full;
    int attempts = 0;
    
    // Find a valid complete sudoku
    do {
        full = random_full_solution();
        attempts++;
        if (attempts > 10) {
            // Fallback - simple sudoku
            full = empty_board();
            solve_inplace(full);
            break;
        }
    } while (!solve_inplace(full)); // Make sure it's valid
    
    Board puzzle = full;
    
    // Remove some cells
    std::vector<std::pair<int,int>> cells;
    for (int i=0; i<9; ++i) 
        for (int j=0; j<9; ++j) 
            cells.push_back({i,j});
    
    std::shuffle(cells.begin(), cells.end(), rng());
    
    int cells_to_remove = 81 - hints_target;
    int removed = 0;
    
    for (auto [r,c] : cells) {
        if (removed >= cells_to_remove) break;
        
        int backup = puzzle[r][c];
        puzzle[r][c] = 0;
        
        // Check if still has unique solution
        Board temp = puzzle;
        int solutions = count_solutions(temp, 2);
        
        if (solutions == 1) {
            removed++;
        } else {
            puzzle[r][c] = backup; // Restore if no unique solution
        }
    }
    
    return puzzle;
}

// --------- Validation ---------
inline bool is_finished_valid(const Board& b) {
    // Check if all cells are filled
    for (int i=0; i<9; ++i)
        for (int j=0; j<9; ++j)
            if (b[i][j] == 0) return false;
    
    // Check validity
    for (int i=0; i<9; ++i) {
        for (int j=0; j<9; ++j) {
            if (!is_valid_move(b, i, j, b[i][j])) {
                return false;
            }
        }
    }
    return true;
}