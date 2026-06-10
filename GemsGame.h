#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>
#include <sstream>
#include <random>
#include <memory>
#include "BonusGem.h"
#include "GemFactory.h"

#pragma comment(lib, "glu32.lib")

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

const int GRID_SIZE = 8;
const int CELL_SIZE = 60;
const int BOARD_OFFSET_X = (WINDOW_WIDTH - GRID_SIZE * CELL_SIZE) / 2;
const int BOARD_OFFSET_Y = (WINDOW_HEIGHT - GRID_SIZE * CELL_SIZE) / 2;

struct Point {
    int x, y;
    Point(int x_ = 0, int y_ = 0) : x(x_), y(y_) {}
};

class GemsGame {
private:
    std::unique_ptr<Gem> grid[GRID_SIZE][GRID_SIZE];
    Point selectedGem;
    bool hasSelected;
    bool isProcessing;
    int score;
    GLFWwindow* window;

    std::mt19937 rng;
    GemFactory factory;

    float colors[GEM_COUNT][3] = {
        {1.0f, 0.2f, 0.2f},
        {0.2f, 1.0f, 0.2f},
        {0.2f, 0.2f, 1.0f},
        {1.0f, 1.0f, 0.2f},
        {1.0f, 0.2f, 1.0f}
    };

public:
    GemsGame();
    void run();

private:
    void printGrid();
    void initGrid();
    bool checkMatches(std::vector<Point>& matches);
    bool checkAndRemoveMatches(bool createBonus);
    void applyGravity();
    void fillEmptyCells();
    void applyBonus(const Point& pos);
    bool trySwap(const Point& p1, const Point& p2);
    void processMatches();
    void handleClick(int mouseX, int mouseY);
    void drawRect(float x, float y, float w, float h, float r, float g, float b);
    void drawStar(float cx, float cy, float radius, float r, float g, float b);
    void drawGem(float x, float y, const Gem* gem);
    void drawBoard();
    void render();

    static void mouseCallback(GLFWwindow* window, int button, int action, int mods);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
};
