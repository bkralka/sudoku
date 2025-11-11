#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <optional>
#include <cstdio>
#include <iostream>
#include "sudoku.hpp"

static constexpr int CELL = 60;
static constexpr int PADDING = 20;
static constexpr int SIZE = CELL*9 + PADDING*2;

struct Game {
    Board givens{};
    Board board{};
    int sel_r = 0, sel_c = 0;
    sf::Clock clock;
    
    int errors = 0;
    const int max_errors = 3;
    int hints_used = 0;
    const int max_hints = 3;
    std::string status;
    sf::Clock statusClock;
    bool flashError = false;
    sf::Clock flashClock;
    bool won = false;
    int hints_target = 32;
};

bool is_conflict_cell(const Board& b, int r, int c) {
    int v = b[r][c]; 
    if (v == 0) return false;
    return !is_valid_move(b, r, c, v);
}

int main() {
    sf::RenderWindow win(sf::VideoMode(SIZE, SIZE + 100), "Sudoku");
    win.setFramerateLimit(30);

    Game g;
    
    auto init_game = [&](int hints) {
        g.hints_target = hints;
        g.givens = generate_puzzle(g.hints_target);
        g.board = g.givens;
        g.sel_r = 0;
        g.sel_c = 0;
        g.clock.restart();
        g.errors = 0;
        g.hints_used = 0;
        g.status = "New game!";
        g.statusClock.restart();
        g.won = false;
        g.flashError = false;
    };
    
    init_game(32);

    // Loading only DejaVu Sans
    sf::Font font;
    bool font_loaded = false;
    
    // Only DejaVu Sans paths
    std::vector<std::string> font_paths = {
        "DejaVuSans.ttf",
        "dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans.ttf"
    };
    
    for (const auto& path : font_paths) {
        std::cout << "Loading font: " << path << std::endl;
        if (font.loadFromFile(path)) {
            std::cout << "Loaded font: " << path << std::endl;
            font_loaded = true;
            break;
        }
    }
    
    if (!font_loaded) {
        std::cout << "ERROR: DejaVuSans.ttf font not found!" << std::endl;
        std::cout << "Install font: sudo apt install fonts-dejavu" << std::endl;
        return 1;
    }

    auto draw_grid = [&](sf::RenderTarget& rt) {
        // Selected cell background
        sf::RectangleShape sel(sf::Vector2f(CELL, CELL));
        sel.setPosition(PADDING + g.sel_c * CELL, PADDING + g.sel_r * CELL);
        sel.setFillColor(sf::Color(200, 220, 255));
        rt.draw(sel);

        // Error flash
        if (g.flashError && g.flashClock.getElapsedTime().asMilliseconds() < 300) {
            sf::RectangleShape flash(sf::Vector2f(CELL, CELL));
            flash.setPosition(PADDING + g.sel_c * CELL, PADDING + g.sel_r * CELL);
            flash.setFillColor(sf::Color(255, 100, 100, 150));
            rt.draw(flash);
        } else {
            g.flashError = false;
        }

        // Numbers
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                int v = g.board[r][c];
                if (v == 0) continue;
                
                sf::Text t;
                t.setFont(font);
                t.setString(std::to_string(v));
                t.setCharacterSize(28);
                
                bool given = (g.givens[r][c] != 0);
                bool conflict = is_conflict_cell(g.board, r, c);
                
                if (conflict) {
                    t.setFillColor(sf::Color::Red);
                } else if (given) {
                    t.setFillColor(sf::Color::Black);
                } else {
                    t.setFillColor(sf::Color(0, 100, 200));
                }
                
                float x = PADDING + c * CELL + CELL * 0.3f;
                float y = PADDING + r * CELL + CELL * 0.2f;
                t.setPosition(x, y);
                rt.draw(t);
            }
        }

        // Grid
        for (int i = 0; i <= 9; ++i) {
            bool thick = (i % 3 == 0);
            int line_width = thick ? 3 : 1;
            
            // Horizontal lines
            sf::RectangleShape h_line(sf::Vector2f(9 * CELL, line_width));
            h_line.setPosition(PADDING, PADDING + i * CELL);
            h_line.setFillColor(sf::Color::Black);
            rt.draw(h_line);
            
            // Vertical lines  
            sf::RectangleShape v_line(sf::Vector2f(line_width, 9 * CELL));
            v_line.setPosition(PADDING + i * CELL, PADDING);
            v_line.setFillColor(sf::Color::Black);
            rt.draw(v_line);
        }
    };

    auto draw_bottom = [&](sf::RenderTarget& rt) {
        int sec = (int)g.clock.getElapsedTime().asSeconds();
        int mm = sec / 60, ss = sec % 60;
        char time_buf[16];
        snprintf(time_buf, sizeof(time_buf), "%02d:%02d", mm, ss);

        // Status bar background
        sf::RectangleShape status_bg(sf::Vector2f(SIZE, 100));
        status_bg.setPosition(0, SIZE);
        status_bg.setFillColor(sf::Color(240, 240, 240));
        rt.draw(status_bg);

        // Main status bar
        sf::Text info;
        info.setFont(font);
        info.setCharacterSize(16);
        info.setFillColor(sf::Color::Black);
        
        std::string status_text = "Time: " + std::string(time_buf) + 
                                 "   Mistakes: " + std::to_string(g.errors) + "/" + std::to_string(g.max_errors) +
                                 "   Hints: " + std::to_string(g.hints_used) + "/" + std::to_string(g.max_hints);
        info.setString(status_text);
        info.setPosition(10.f, SIZE + 10.f);
        rt.draw(info);

        // Second line - controls
        sf::Text controls;
        controls.setFont(font);
        controls.setCharacterSize(14);
        controls.setFillColor(sf::Color(0, 0, 139)); // DarkBlue jako RGB
        controls.setString("F1-Easy  F2-Medium  F3-Hard  N-New  H-Hint");
        controls.setPosition(10.f, SIZE + 35.f);
        rt.draw(controls);

        // Status message
        if (!g.status.empty() && g.statusClock.getElapsedTime().asSeconds() < 3.0f) {
            sf::Text status_msg;
            status_msg.setFont(font);
            status_msg.setCharacterSize(16);
            status_msg.setFillColor(sf::Color(180, 0, 0));
            status_msg.setString(g.status);
            
            // Center the message
            float text_width = status_msg.getLocalBounds().width;
            status_msg.setPosition((SIZE - text_width) / 2, SIZE + 60.f);
            rt.draw(status_msg);
        }

        // Win/lose message
        if (g.won || g.errors >= g.max_errors) {
            sf::RectangleShape overlay(sf::Vector2f(SIZE, 100));
            overlay.setPosition(0, SIZE / 2 - 50);
            overlay.setFillColor(sf::Color(255, 255, 255, 230));
            rt.draw(overlay);
            
            sf::Text big_text;
            big_text.setFont(font);
            big_text.setCharacterSize(24);
            big_text.setStyle(sf::Text::Bold);
            
            if (g.won) {
                big_text.setString("CONGRATULATIONS! You won!\nN - new game");
                big_text.setFillColor(sf::Color(0, 150, 0));
            } else {
                big_text.setString("GAME OVER! Too many mistakes.\nN - new game");
                big_text.setFillColor(sf::Color(150, 0, 0));
            }
            
            // Center text
            sf::FloatRect text_bounds = big_text.getLocalBounds();
            big_text.setPosition((SIZE - text_bounds.width) / 2, SIZE / 2 - 30);
            rt.draw(big_text);
        }
    };

    // Main loop
    while (win.isOpen()) {
        sf::Event ev;
        while (win.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) {
                win.close();
                break;
            }

            if (ev.type == sf::Event::MouseButtonPressed && ev.mouseButton.button == sf::Mouse::Left) {
                int x = ev.mouseButton.x - PADDING;
                int y = ev.mouseButton.y - PADDING;
                if (x >= 0 && x < 9*CELL && y >= 0 && y < 9*CELL) {
                    g.sel_c = x / CELL;
                    g.sel_r = y / CELL;
                }
            }

            if (ev.type == sf::Event::KeyPressed) {
                auto k = ev.key.code;

                // Navigation
                if (k == sf::Keyboard::Up)    g.sel_r = (g.sel_r - 1 + 9) % 9;
                if (k == sf::Keyboard::Down)  g.sel_r = (g.sel_r + 1) % 9;
                if (k == sf::Keyboard::Left)  g.sel_c = (g.sel_c - 1 + 9) % 9;
                if (k == sf::Keyboard::Right) g.sel_c = (g.sel_c + 1) % 9;

                // New game
                if (k == sf::Keyboard::N) { init_game(g.hints_target); }
                if (k == sf::Keyboard::F1) { init_game(38); } // Easy
                if (k == sf::Keyboard::F2) { init_game(32); } // Medium  
                if (k == sf::Keyboard::F3) { init_game(26); } // Hard

                // If game finished, block input
                if (g.won || g.errors >= g.max_errors) continue;

                int r = g.sel_r, c = g.sel_c;

                // Digits 1-9
                int digit = -1;
                if (k >= sf::Keyboard::Num1 && k <= sf::Keyboard::Num9)
                    digit = k - sf::Keyboard::Num0;
                else if (k >= sf::Keyboard::Numpad1 && k <= sf::Keyboard::Numpad9)
                    digit = k - sf::Keyboard::Numpad0;

                if (digit >= 1 && digit <= 9) {
                    if (g.givens[r][c] != 0) {
                        g.errors++;
                        g.status = "Cannot change starting number! Mistake " + 
                                  std::to_string(g.errors) + "/" + std::to_string(g.max_errors);
                        g.statusClock.restart();
                        g.flashError = true;
                        g.flashClock.restart();
                    } else {
                        g.board[r][c] = digit;
                        
                        // Check conflict
                        if (is_conflict_cell(g.board, r, c)) {
                            g.errors++;
                            g.status = "Conflict! Mistake " + 
                                      std::to_string(g.errors) + "/" + std::to_string(g.max_errors);
                            g.statusClock.restart();
                            g.flashError = true;
                            g.flashClock.restart();
                        } else {
                            g.status = "";
                            
                            // Check win
                            if (is_finished_valid(g.board)) {
                                g.won = true;
                                g.status = "YOU WON!";
                                g.statusClock.restart();
                            }
                        }
                    }
                }

                // Clear cell
                if (k == sf::Keyboard::BackSpace || k == sf::Keyboard::Delete || 
                    k == sf::Keyboard::Num0 || k == sf::Keyboard::Numpad0) {
                    if (g.givens[r][c] == 0) {
                        g.board[r][c] = 0;
                        g.status = "";
                    } else {
                        g.errors++;
                        g.status = "Cannot clear starting number! Mistake " + 
                                  std::to_string(g.errors) + "/" + std::to_string(g.max_errors);
                        g.statusClock.restart();
                        g.flashError = true;
                        g.flashClock.restart();
                    }
                }

                // Hint
                if (k == sf::Keyboard::H) {
                    // Check if can use another hint
                    if (g.hints_used >= g.max_hints) {
                        g.status = "You've used all hints!";
                        g.statusClock.restart();
                        continue;
                    }

                    bool helped = false;
                    for (int i = 0; i < 9 && !helped; ++i) {
                        for (int j = 0; j < 9 && !helped; ++j) {
                            if (g.board[i][j] == 0 && g.givens[i][j] == 0) {
                                int candidate = 0, count = 0;
                                for (int v = 1; v <= 9; ++v) {
                                    if (is_valid_move(g.board, i, j, v)) {
                                        candidate = v;
                                        count++;
                                    }
                                }
                                if (count == 1) {
                                    g.board[i][j] = candidate;
                                    g.hints_used++;
                                    helped = true;
                                    g.status = "Hint " + std::to_string(g.hints_used) + 
                                              "/" + std::to_string(g.max_hints) + " used!";
                                    g.statusClock.restart();
                                    
                                    if (is_finished_valid(g.board)) {
                                        g.won = true;
                                        g.status = "YOU WON!";
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    if (!helped) {
                        g.status = "No hints available";
                        g.statusClock.restart();
                    }
                }
            }
        }

        win.clear(sf::Color::White);
        draw_grid(win);
        draw_bottom(win);
        win.display();
    }

    return 0;
}