# Sudoku SFML 🧩

Gra Sudoku napisana w C++ z użyciem SFML.

## Funkcje
- generowanie poziomów trudności (easy / medium / hard)
- walidacja ruchów
- licznik czasu
- limit błędów (3)
- podpowiedzi (H)
- GUI w SFML

## Uruchamianie
```bash
sudo apt install libsfml-dev
g++ -std=c++20 -O2 sfml_main.cpp -o sudoku_gui -lsfml-graphics -lsfml-window -lsfml-system
./sudoku_gui
