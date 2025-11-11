# 🧩 Sudoku SFML

A Sudoku game written in **C++** using **SFML**.

## Features
- Puzzle generation with multiple difficulty levels (easy / medium / hard)  
- Move validation (checks for row, column, and box conflicts)  
- Timer  
- Mistake limit (3)  
- Hint system (press **H**)  
- Graphical User Interface built with SFML  

## How to Run
```bash
sudo apt install libsfml-dev
g++ -std=c++20 -O2 sfml_main.cpp -o sudoku_gui -lsfml-graphics -lsfml-window -lsfml-system
./sudoku_gui
