#include "GemsGame.h"

GemsGame::GemsGame()
    : hasSelected(false), isProcessing(false), score(0),
    window(nullptr),
    rng(std::random_device{}()),  
    factory(rng)
{
    initGrid();
}

void GemsGame::printGrid() {
    std::cout << "=== GAME FIELD ===" << std::endl;
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            char symbol;
            switch (grid[i][j]->type) {
            case GEM_RED:    symbol = 'R'; break;
            case GEM_GREEN:  symbol = 'G'; break;
            case GEM_BLUE:   symbol = 'B'; break;
            case GEM_YELLOW: symbol = 'Y'; break;
            case GEM_PURPLE: symbol = 'P'; break;
            default:         symbol = '?';
            }
            if (grid[i][j]->isBonus()) {
                if (grid[i][j]->getBonusType() == BONUS_RECOLOR) symbol = '*';
                else if (grid[i][j]->getBonusType() == BONUS_BOMB) symbol = '!';
            }
            std::cout << symbol << " ";
        }
        std::cout << std::endl;
    }
    std::cout << "Score: " << score << std::endl;
}

void GemsGame::initGrid() {
    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++)
            grid[i][j] = factory.createRandom();

    while (checkAndRemoveMatches(false)) {
        applyGravity();
        fillEmptyCells();
    }
}

bool GemsGame::checkMatches(std::vector<Point>& matches) {
    matches.clear();
    bool found = false;
    bool marked[GRID_SIZE][GRID_SIZE] = {};

    for (int row = 0; row < GRID_SIZE; row++) {
        int len = 1;
        for (int col = 1; col <= GRID_SIZE; col++) {
            if (col < GRID_SIZE && grid[row][col]->type == grid[row][col - 1]->type
                && !grid[row][col]->isBonus()) {
                len++;
            }
            else {
                if (len >= 3) {
                    for (int k = col - len; k < col; k++) {
                        if (!marked[row][k]) {
                            matches.push_back(Point(row, k));
                            marked[row][k] = true;
                        }
                    }
                    found = true;
                }
                len = 1;
            }
        }
    }

    for (int col = 0; col < GRID_SIZE; col++) {
        int len = 1;
        for (int row = 1; row <= GRID_SIZE; row++) {
            if (row < GRID_SIZE && grid[row][col]->type == grid[row - 1][col]->type
                && !grid[row][col]->isBonus()) {
                len++;
            }
            else {
                if (len >= 3) {
                    for (int k = row - len; k < row; k++) {
                        if (!marked[k][col]) {
                            matches.push_back(Point(k, col));
                            marked[k][col] = true;
                        }
                    }
                    found = true;
                }
                len = 1;
            }
        }
    }

    return found;
}

bool GemsGame::checkAndRemoveMatches(bool createBonus) {
    std::vector<Point> matches;
    if (!checkMatches(matches)) return false;

    std::uniform_int_distribution<int> d10(0, 9);   
    std::uniform_int_distribution<int> d100(0, 99);

    for (const Point& p : matches) {
        if (createBonus && d10(rng) < 3) {
            for (int dx = -3; dx <= 3; dx++) {
                for (int dy = -3; dy <= 3; dy++) {
                    if (abs(dx) + abs(dy) > 3) continue; 
                    int nx = p.x + dx;
                    int ny = p.y + dy;
                    if (nx >= 0 && nx < GRID_SIZE && ny >= 0 && ny < GRID_SIZE) {
                        if (d100(rng) < 10 && !grid[nx][ny]->isBonus()) {
                            grid[nx][ny] = factory.createBonus(grid[p.x][p.y]->type);
                        }
                    }
                }
            }
        }
        score += 10;
        grid[p.x][p.y] = factory.createRandom();
    }

    std::stringstream ss;
    ss << "GEMS - Score: " << score;
    glfwSetWindowTitle(window, ss.str().c_str());

    return true;
}

void GemsGame::applyGravity() {
    for (int col = 0; col < GRID_SIZE; col++) {
        std::vector<std::unique_ptr<Gem>> columnGems;
        for (int row = GRID_SIZE - 1; row >= 0; row--) {
            if (!(grid[row][col]->type == GEM_RED && !grid[row][col]->isBonus()))
                columnGems.push_back(grid[row][col]->clone());
        }
        while ((int)columnGems.size() < GRID_SIZE)
            columnGems.push_back(factory.createRandom());

        std::reverse(columnGems.begin(), columnGems.end());
        for (int row = 0; row < GRID_SIZE; row++)
            grid[row][col] = std::move(columnGems[row]);
    }
}

void GemsGame::fillEmptyCells() {
    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++)
            if (grid[i][j]->type == GEM_RED && !grid[i][j]->isBonus())
                grid[i][j] = factory.createRandom();
}

void GemsGame::applyBonus(const Point& pos) {
    if (!grid[pos.x][pos.y]->isBonus()) return;

    std::uniform_int_distribution<int> gridDist(0, GRID_SIZE - 1);

    if (grid[pos.x][pos.y]->getBonusType() == BONUS_RECOLOR) {
        GemType sourceColor = grid[pos.x][pos.y]->type;
        grid[pos.x][pos.y] = std::make_unique<Gem>(sourceColor);

        int painted = 0;
        int attempts = 0;
        while (painted < 2 && attempts < 200) {
            attempts++;
            std::uniform_int_distribution<int> d(-3, 3);
            int dx = d(rng);
            int dy = d(rng);
            if (abs(dx) + abs(dy) == 0 || abs(dx) + abs(dy) > 3) continue;
            int nx = pos.x + dx;
            int ny = pos.y + dy;
            if (nx < 0 || nx >= GRID_SIZE || ny < 0 || ny >= GRID_SIZE) continue;
            grid[nx][ny] = std::make_unique<Gem>(sourceColor);
            painted++;
        }
    }
    else if (grid[pos.x][pos.y]->getBonusType() == BONUS_BOMB) {
        int destroyed = 0;
        int attempts = 0;
        while (destroyed < 5 && attempts < 200) {
            attempts++;
            int nx = gridDist(rng);
            int ny = gridDist(rng);
            if (!(nx == pos.x && ny == pos.y)) {
                grid[nx][ny] = factory.createRandom();
                destroyed++;
            }
        }
        grid[pos.x][pos.y] = factory.createRandom();
    }
}

bool GemsGame::trySwap(const Point& p1, const Point& p2) {
    if (abs(p1.x - p2.x) + abs(p1.y - p2.y) != 1) return false;

    std::cout << "Swapping [" << p1.x << "][" << p1.y
        << "] with [" << p2.x << "][" << p2.y << "]" << std::endl;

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

void GemsGame::processMatches() {
    isProcessing = true;

    while (true) {
        if (!checkAndRemoveMatches(true)) break;
        applyGravity();
        fillEmptyCells();
    }

    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++)
            if (grid[i][j]->isBonus())
                applyBonus(Point(i, j));

    while (checkAndRemoveMatches(true)) {
        applyGravity();
        fillEmptyCells();
    }

    isProcessing = false;
    printGrid();
}

void GemsGame::handleClick(int mouseX, int mouseY) {
    if (isProcessing) return;

    int col = (mouseX - BOARD_OFFSET_X) / CELL_SIZE;
    int row = (mouseY - BOARD_OFFSET_Y) / CELL_SIZE;

    if (col < 0 || col >= GRID_SIZE || row < 0 || row >= GRID_SIZE) {
        hasSelected = false;
        return;
    }

    if (!hasSelected) {
        selectedGem = Point(row, col);
        hasSelected = true;
        std::cout << "Selected gem at [" << row << "][" << col << "] Type: "
            << grid[row][col]->type << std::endl;
    }
    else {
        Point newGem(row, col);
        int dx = abs(selectedGem.x - newGem.x);
        int dy = abs(selectedGem.y - newGem.y);

        if ((dx == 1 && dy == 0) || (dx == 0 && dy == 1)) {
            std::cout << "Attempting swap..." << std::endl;
            if (trySwap(selectedGem, newGem))
                std::cout << "Swap successful!" << std::endl;
            else
                std::cout << "Swap failed - no match formed" << std::endl;
            hasSelected = false;
        }
        else {
            std::cout << "Not adjacent, selecting new gem" << std::endl;
            selectedGem = newGem;
        }
    }
}

void GemsGame::drawRect(float x, float y, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y);
    glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
    glColor3f(0.3f, 0.3f, 0.3f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y); glVertex2f(x + w, y);
    glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void GemsGame::drawStar(float cx, float cy, float radius, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 5; i++) {
        float angle1 = i * 72 * 3.14159f / 180 - 90;
        float angle2 = (i * 72 + 36) * 3.14159f / 180 - 90;
        float angle3 = (i * 72 + 72) * 3.14159f / 180 - 90;
        float x1 = cx + radius * cos(angle1), y1 = cy + radius * sin(angle1);
        float x2 = cx + radius * 0.4f * cos(angle2), y2 = cy + radius * 0.4f * sin(angle2);
        float x3 = cx + radius * cos(angle3), y3 = cy + radius * sin(angle3);
        glVertex2f(x1, y1); glVertex2f(x2, y2); glVertex2f(x3, y3);
    }
    glEnd();
}

void GemsGame::drawGem(float x, float y, const Gem* gem) {
    drawRect(x, y, CELL_SIZE - 2, CELL_SIZE - 2,
        colors[gem->type][0], colors[gem->type][1], colors[gem->type][2]);

    glColor4f(1.0f, 1.0f, 1.0f, 0.3f);
    glBegin(GL_QUADS);
    glVertex2f(x + 2, y + 2); glVertex2f(x + CELL_SIZE - 4, y + 2);
    glVertex2f(x + CELL_SIZE - 4, y + CELL_SIZE / 3); glVertex2f(x + 2, y + CELL_SIZE / 3);
    glEnd();

    if (gem->isBonus()) {
        float cx = x + CELL_SIZE / 2, cy = y + CELL_SIZE / 2;
        if (gem->getBonusType() == BONUS_RECOLOR)
            drawStar(cx, cy, 12, 1.0f, 1.0f, 0.5f);
        else if (gem->getBonusType() == BONUS_BOMB) {
            drawStar(cx, cy, 15, 0.8f, 0.2f, 0.2f);
            glColor3f(0.0f, 0.0f, 0.0f);
            glPointSize(4.0f);
            glBegin(GL_POINTS);
            glVertex2f(cx, cy);
            glEnd();
        }
    }
}

void GemsGame::drawBoard() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            float x = BOARD_OFFSET_X + j * CELL_SIZE;
            float y = BOARD_OFFSET_Y + i * CELL_SIZE;
            drawGem(x, y, grid[i][j].get());
        }
    }
    if (hasSelected) {
        float x = BOARD_OFFSET_X + selectedGem.y * CELL_SIZE;
        float y = BOARD_OFFSET_Y + selectedGem.x * CELL_SIZE;
        glColor3f(1.0f, 1.0f, 0.0f);
        glLineWidth(4.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x, y); glVertex2f(x + CELL_SIZE, y);
        glVertex2f(x + CELL_SIZE, y + CELL_SIZE); glVertex2f(x, y + CELL_SIZE);
        glEnd();
    }
}

void GemsGame::render() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0.05f, 0.05f, 0.1f);
    drawBoard();
    glfwSwapBuffers(window);
}

void GemsGame::mouseCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        GemsGame* game = static_cast<GemsGame*>(glfwGetWindowUserPointer(window));
        game->handleClick(static_cast<int>(xpos), static_cast<int>(ypos));
    }
}

void GemsGame::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void GemsGame::run() {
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

    std::cout << "\n=== GEMS GAME ===" << std::endl;
    std::cout << "HOW TO PLAY:" << std::endl;
    std::cout << "1. Click on a gem to select it (yellow border)" << std::endl;
    std::cout << "2. Click on an adjacent gem (up/down/left/right) to swap" << std::endl;
    std::cout << "3. Match 3 or more gems of same color to destroy them" << std::endl;
    std::cout << "4. Score appears in window title" << std::endl;
    std::cout << "5. Bonuses:" << std::endl;
    std::cout << "   - Yellow star: Recolor (changes 2 gems in radius 3 to its color)" << std::endl;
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