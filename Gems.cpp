#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include <sstream>

#pragma comment(lib, "glu32.lib")


#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

// Константы игры
const int GRID_SIZE = 8;
const int CELL_SIZE = 60;
const int BOARD_OFFSET_X = (WINDOW_WIDTH - GRID_SIZE * CELL_SIZE) / 2;
const int BOARD_OFFSET_Y = (WINDOW_HEIGHT - GRID_SIZE * CELL_SIZE) / 2;

enum GemType {
    GEM_RED = 0,
    GEM_GREEN,
    GEM_BLUE,
    GEM_YELLOW,
    GEM_PURPLE,
    GEM_COUNT
};

enum BonusType {
    BONUS_NONE = -1,
    BONUS_RECOLOR = 0,
    BONUS_BOMB
};

struct Gem {
    GemType type;
    BonusType bonus;
    bool isBonus;

    Gem() : type(GEM_RED), bonus(BONUS_NONE), isBonus(false) {}
    Gem(GemType t) : type(t), bonus(BONUS_NONE), isBonus(false) {}
};

struct Point {
    int x, y;
    Point(int x_ = 0, int y_ = 0) : x(x_), y(y_) {}
};

class GemsGame {
private:
    Gem grid[GRID_SIZE][GRID_SIZE];
    Point selectedGem;
    bool hasSelected;
    bool isProcessing;
    int score;
    GLFWwindow* window;

    float colors[GEM_COUNT][3] = {
        {1.0f, 0.2f, 0.2f},    // RED
        {0.2f, 1.0f, 0.2f},    // GREEN
        {0.2f, 0.2f, 1.0f},    // BLUE
        {1.0f, 1.0f, 0.2f},    // YELLOW
        {1.0f, 0.2f, 1.0f}     // PURPLE
    };

public:
    GemsGame() : hasSelected(false), isProcessing(false), score(0) {
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        initGrid();
    }

    void printGrid() {
        std::cout << "=== GAME FIELD ===" << std::endl;
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                char symbol;
                switch (grid[i][j].type) {
                case GEM_RED: symbol = 'R'; break;
                case GEM_GREEN: symbol = 'G'; break;
                case GEM_BLUE: symbol = 'B'; break;
                case GEM_YELLOW: symbol = 'Y'; break;
                case GEM_PURPLE: symbol = 'P'; break;
                default: symbol = '?';
                }
                if (grid[i][j].isBonus) {
                    if (grid[i][j].bonus == BONUS_RECOLOR) symbol = '*';
                    else if (grid[i][j].bonus == BONUS_BOMB) symbol = '!';
                }
                std::cout << symbol << " ";
            }
            std::cout << std::endl;
        }
        std::cout << "Score: " << score << std::endl;
    }

    void initGrid() {
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                grid[i][j] = Gem(static_cast<GemType>(std::rand() % GEM_COUNT));
            }
        }

        while (checkAndRemoveMatches(false)) {
            applyGravity();
            fillEmptyCells();
        }
    }

    bool checkMatches(std::vector<Point>& matches) {
        matches.clear();
        bool found = false;

        // Горизонтальные линии
        for (int row = 0; row < GRID_SIZE; row++) {
            int len = 1;
            for (int col = 1; col <= GRID_SIZE; col++) {
                if (col < GRID_SIZE && grid[row][col].type == grid[row][col - 1].type && !grid[row][col].isBonus) {
                    len++;
                }
                else {
                    if (len >= 3) {
                        for (int k = col - len; k < col; k++) {
                            matches.push_back(Point(row, k));
                        }
                        found = true;
                    }
                    len = 1;
                }
            }
        }

        // Вертикальные линии
        for (int col = 0; col < GRID_SIZE; col++) {
            int len = 1;
            for (int row = 1; row <= GRID_SIZE; row++) {
                if (row < GRID_SIZE && grid[row][col].type == grid[row - 1][col].type && !grid[row][col].isBonus) {
                    len++;
                }
                else {
                    if (len >= 3) {
                        for (int k = row - len; k < row; k++) {
                            matches.push_back(Point(k, col));
                        }
                        found = true;
                    }
                    len = 1;
                }
            }
        }

        return found;
    }

    bool checkAndRemoveMatches(bool createBonus) {
        std::vector<Point> matches;
        if (!checkMatches(matches)) return false;

        for (const Point& p : matches) {
            if (createBonus && std::rand() % 10 < 3) {
                // Генерация бонуса в радиусе 3
                for (int dx = -3; dx <= 3; dx++) {
                    for (int dy = -3; dy <= 3; dy++) {
                        int nx = p.x + dx;
                        int ny = p.y + dy;
                        if (nx >= 0 && nx < GRID_SIZE && ny >= 0 && ny < GRID_SIZE) {
                            if (std::rand() % 100 < 10 && !grid[nx][ny].isBonus) {
                                grid[nx][ny].isBonus = true;
                                grid[nx][ny].bonus = static_cast<BonusType>(std::rand() % 2);
                                grid[nx][ny].type = grid[p.x][p.y].type;
                            }
                        }
                    }
                }
            }
            score += 10;
            grid[p.x][p.y].type = GEM_RED;
            grid[p.x][p.y].isBonus = false;
        }

        std::stringstream ss;
        ss << "GEMS - Score: " << score;
        glfwSetWindowTitle(window, ss.str().c_str());

        return true;
    }

    void applyGravity() {
        for (int col = 0; col < GRID_SIZE; col++) {
            std::vector<Gem> columnGems;
            for (int row = GRID_SIZE - 1; row >= 0; row--) {
                if (grid[row][col].type != GEM_RED || grid[row][col].isBonus) {
                    columnGems.push_back(grid[row][col]);
                }
            }

            while (columnGems.size() < GRID_SIZE) {
                columnGems.push_back(Gem(static_cast<GemType>(std::rand() % GEM_COUNT)));
            }

            std::reverse(columnGems.begin(), columnGems.end());
            for (int row = 0; row < GRID_SIZE; row++) {
                grid[row][col] = columnGems[row];
            }
        }
    }

    void fillEmptyCells() {
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                if (grid[i][j].type == GEM_RED && !grid[i][j].isBonus) {
                    grid[i][j] = Gem(static_cast<GemType>(std::rand() % GEM_COUNT));
                }
            }
        }
    }

    void applyBonus(const Point& pos) {
        if (!grid[pos.x][pos.y].isBonus) return;

        if (grid[pos.x][pos.y].bonus == BONUS_RECOLOR) {
            GemType sourceColor = grid[pos.x][pos.y].type;
            grid[pos.x][pos.y].type = sourceColor;

            int painted = 0;
            while (painted < 2) {
                int nx = std::rand() % GRID_SIZE;
                int ny = std::rand() % GRID_SIZE;
                if ((abs(nx - pos.x) > 1 || abs(ny - pos.y) > 1) && !(nx == pos.x && ny == pos.y)) {
                    grid[nx][ny].type = sourceColor;
                    grid[nx][ny].isBonus = false;
                    painted++;
                }
            }
        }
        else if (grid[pos.x][pos.y].bonus == BONUS_BOMB) {
            int destroyed = 0;
            while (destroyed < 5) {
                int nx = std::rand() % GRID_SIZE;
                int ny = std::rand() % GRID_SIZE;
                if (!(nx == pos.x && ny == pos.y)) {
                    grid[nx][ny] = Gem(static_cast<GemType>(std::rand() % GEM_COUNT));
                    destroyed++;
                }
            }
            grid[pos.x][pos.y] = Gem(static_cast<GemType>(std::rand() % GEM_COUNT));
        }

        grid[pos.x][pos.y].isBonus = false;
        grid[pos.x][pos.y].bonus = BONUS_NONE;
    }

    bool trySwap(const Point& p1, const Point& p2) {
        if (abs(p1.x - p2.x) + abs(p1.y - p2.y) != 1) return false;

        std::cout << "Swapping [" << p1.x << "][" << p1.y << "] with [" << p2.x << "][" << p2.y << "]" << std::endl;

        std::swap(grid[p1.x][p1.y], grid[p2.x][p2.y]);

        std::vector<Point> matches;
        if (checkMatches(matches)) {
            std::cout << "Match found! Processing..." << std::endl;
            processMatches();
            return true;
        }
        else {
            std::cout << "No match, swapping back" << std::endl;
            std::swap(grid[p1.x][p1.y], grid[p2.x][p2.y]);
            return false;
        }
    }

    void processMatches() {
        isProcessing = true;

        while (true) {
            if (!checkAndRemoveMatches(true)) break;
            applyGravity();
            fillEmptyCells();
        }

        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                if (grid[i][j].isBonus) {
                    applyBonus(Point(i, j));
                }
            }
        }

        // Проверяем новые возможные матчи после бонусов
        while (checkAndRemoveMatches(true)) {
            applyGravity();
            fillEmptyCells();
        }

        isProcessing = false;
        printGrid(); // Выводим состояние поля после обработки
    }

    void handleClick(int mouseX, int mouseY) {
        if (isProcessing) return;

        // Переводим экранные координаты в индексы сетки
        int col = (mouseX - BOARD_OFFSET_X) / CELL_SIZE;
        int row = (mouseY - BOARD_OFFSET_Y) / CELL_SIZE;

        if (col < 0 || col >= GRID_SIZE || row < 0 || row >= GRID_SIZE) {
            hasSelected = false;
            return;
        }

        if (!hasSelected) {
            // Выбор первого самоцвета
            selectedGem = Point(row, col);
            hasSelected = true;
            std::cout << "Selected gem at [" << row << "][" << col << "] Type: "
                << grid[row][col].type << std::endl;
        }
        else {
            // Проверяем, что кликнули на соседний самоцвет
            Point newGem(row, col);
            int dx = abs(selectedGem.x - newGem.x);
            int dy = abs(selectedGem.y - newGem.y);

            if ((dx == 1 && dy == 0) || (dx == 0 && dy == 1)) {
                // Соседние - пробуем обменять
                std::cout << "Attempting swap..." << std::endl;
                if (trySwap(selectedGem, newGem)) {
                    std::cout << "Swap successful!" << std::endl;
                }
                else {
                    std::cout << "Swap failed - no match formed" << std::endl;
                }
                hasSelected = false;
            }
            else {
                // Не соседние - просто выбираем новый самоцвет
                std::cout << "Not adjacent, selecting new gem" << std::endl;
                selectedGem = newGem;
            }
        }
    }

    void drawRect(float x, float y, float w, float h, float r, float g, float b) {
        glColor3f(r, g, b);
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
        glEnd();

        glColor3f(0.3f, 0.3f, 0.3f);
        glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
        glEnd();
    }

    void drawStar(float cx, float cy, float radius, float r, float g, float b) {
        glColor3f(r, g, b);
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < 5; i++) {
            float angle1 = i * 72 * 3.14159f / 180 - 90;
            float angle2 = (i * 72 + 36) * 3.14159f / 180 - 90;
            float angle3 = (i * 72 + 72) * 3.14159f / 180 - 90;

            float x1 = cx + radius * cos(angle1);
            float y1 = cy + radius * sin(angle1);
            float x2 = cx + radius * 0.4f * cos(angle2);
            float y2 = cy + radius * 0.4f * sin(angle2);
            float x3 = cx + radius * cos(angle3);
            float y3 = cy + radius * sin(angle3);

            glVertex2f(x1, y1);
            glVertex2f(x2, y2);
            glVertex2f(x3, y3);
        }
        glEnd();
    }

    void drawGem(float x, float y, const Gem& gem) {
        drawRect(x, y, CELL_SIZE - 2, CELL_SIZE - 2,
            colors[gem.type][0], colors[gem.type][1], colors[gem.type][2]);

        glColor4f(1.0f, 1.0f, 1.0f, 0.3f);
        glBegin(GL_QUADS);
        glVertex2f(x + 2, y + 2);
        glVertex2f(x + CELL_SIZE - 4, y + 2);
        glVertex2f(x + CELL_SIZE - 4, y + CELL_SIZE / 3);
        glVertex2f(x + 2, y + CELL_SIZE / 3);
        glEnd();

        if (gem.isBonus) {
            float cx = x + CELL_SIZE / 2;
            float cy = y + CELL_SIZE / 2;
            if (gem.bonus == BONUS_RECOLOR) {
                drawStar(cx, cy, 12, 1.0f, 1.0f, 0.5f);  // Желтая звезда
            }
            else if (gem.bonus == BONUS_BOMB) {
                drawStar(cx, cy, 15, 0.8f, 0.2f, 0.2f);  // Красная звезда
                // Рисуем точку в центре для бомбы
                glColor3f(0.0f, 0.0f, 0.0f);
                glPointSize(4.0f);
                glBegin(GL_POINTS);
                glVertex2f(cx, cy);
                glEnd();
            }
        }
    }

    void drawBoard() {
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                float x = BOARD_OFFSET_X + j * CELL_SIZE;
                float y = BOARD_OFFSET_Y + i * CELL_SIZE;
                drawGem(x, y, grid[i][j]);
            }
        }

        if (hasSelected) {
            float x = BOARD_OFFSET_X + selectedGem.y * CELL_SIZE;
            float y = BOARD_OFFSET_Y + selectedGem.x * CELL_SIZE;
            glColor3f(1.0f, 1.0f, 0.0f);
            glLineWidth(4.0f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(x, y);
            glVertex2f(x + CELL_SIZE, y);
            glVertex2f(x + CELL_SIZE, y + CELL_SIZE);
            glVertex2f(x, y + CELL_SIZE);
            glEnd();
        }
    }

    void render() {
        glClear(GL_COLOR_BUFFER_BIT);

        // Фон
        drawRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0.05f, 0.05f, 0.1f);

        // Игровое поле
        drawBoard();

        glfwSwapBuffers(window);
    }

    static void mouseCallback(GLFWwindow* window, int button, int action, int mods) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            double xpos, ypos;
            glfwGetCursorPos(window, &xpos, &ypos);
            GemsGame* game = static_cast<GemsGame*>(glfwGetWindowUserPointer(window));
            game->handleClick(static_cast<int>(xpos), static_cast<int>(ypos));
        }
    }

    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }
    }

    void run() {
        if (!glfwInit()) {
            std::cerr << "Failed to initialize GLFW" << std::endl;
            return;
        }

        glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);
        window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "GEMS - Score: 0", nullptr, nullptr);

        if (!window) {
            std::cerr << "Failed to create window" << std::endl;
            glfwTerminate();
            return;
        }

        glfwMakeContextCurrent(window);
        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK) {
            std::cerr << "Failed to initialize GLEW" << std::endl;
            return;
        }

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1); 
        glMatrixMode(GL_MODELVIEW);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glfwSetMouseButtonCallback(window, mouseCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetWindowUserPointer(window, this);

        //Инструкции
        std::cout << "\n=== GEMS GAME ===" << std::endl;
        std::cout << "HOW TO PLAY:" << std::endl;
        std::cout << "1. Click on a gem to select it (yellow border)" << std::endl;
        std::cout << "2. Click on an adjacent gem (up/down/left/right) to swap" << std::endl;
        std::cout << "3. Match 3 or more gems of same color to destroy them" << std::endl;
        std::cout << "4. Score appears in window title" << std::endl;
        std::cout << "5. Bonuses:" << std::endl;
        std::cout << "   - Yellow star: Recolor (changes 2 random gems to its color)" << std::endl;
        std::cout << "   - Red star: Bomb (destroys 5 random gems)" << std::endl;
        std::cout << "6. Press ESC to exit" << std::endl;
        std::cout << "\nStarting game...\n" << std::endl;
        printGrid();

        while (!glfwWindowShouldClose(window)) {
            render();
            glfwPollEvents();
        }

        glfwDestroyWindow(window);
        glfwTerminate();
    }
};

int main() {
    GemsGame game;
    game.run();
    return 0;
}