#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <queue>
#include <list>
#include <set>
#include <map>
#include <iostream>
#include <cmath>
#include <optional>
#include <unordered_map>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <cstdint>

using namespace std;

// ------------------------------------------------------------------
// CONFIGURATION
// ------------------------------------------------------------------
const int TILE_SIZE = 25;
const float PACMAN_SPEED = 150.f;
const float GHOST_SPEED = 140.f;

using Key = sf::Keyboard::Key;

enum class Direction { None, Up, Down, Left, Right };
enum class GameState { StartScreen, DifficultySelect, GetReady, Playing, GameOver, Win, Leaderboard };

const char WALL = '#';
const char PELLET = '.';
const char POWER = 'o';
const char EMPTY = ' ';
const char GATE = '-';

// ------------------------------------------------------------------
// MAPS
// ------------------------------------------------------------------

//2D grid - treating it as an implicit graph - for BFS
//access: O(1) - direct index access- constant time req 
vector<string> MAP_EASY = {
    "############################",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#o####.#####.##.#####.####o#",
    "#.####.#####.##.#####.####.#",
    "#..........................#",
    "#.####.##.########.##.####.#",
    "#.####.##.########.##.####.#",
    "#......##....##....##......#",
    "######.##### ## #####.######",
    "     #.##### ## #####.#     ",
    "     #.##          ##.#     ",
    "     #.## ###--### ##.#     ",
    "######.## #      # ##.######",
    "      .   #      #   .      ",
    "######.## #      # ##.######",
    "     #.## ######## ##.#     ",
    "     #.##          ##.#     ",
    "     #.## ######## ##.#     ",
    "######.## ######## ##.######",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#.####.#####.##.#####.####.#",
    "#o..##................##..o#",
    "###.##.##.########.##.##.###",
    "###.##.##.########.##.##.###",
    "#......##....##....##......#",
    "#.##########.##.##########.#",
    "#.##########.##.##########.#",
    "#..........................#",
    "############################"
};

vector<string> MAP_MEDIUM = {
    "############################",
    "#............##............#",
    "#.##########.##.##########.#",
    "#o#........#.##.#........#o#",
    "#.#.######.#.##.#.######.#.#",
    "#.#.#    #.#.##.#.#    #.#.#",
    "#.#.######.#.##.#.######.#.#",
    "#..........................#",
    "#.####.####.####.####.####.#",
    "#.####.####.####.####.####.#",
    "#..........................#",
    "######.#####.##.#####.######",
    "     #.#####.##.#####.#     ",
    "     #.##..........##.#     ",
    "     #.##.###--###.##.#     ",
    "######.##.#      #.##.######",
    "      ....#      #....      ",
    "######.##.#      #.##.######",
    "     #.##.########.##.#     ",
    "     #.##..........##.#     ",
    "     #.##.########.##.#     ",
    "######.##.########.##.######",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#o..##.......##.......##..o#",
    "###.##.#####.##.#####.##.###",
    "#......#............#......#",
    "#.####.#.##########.#.####.#",
    "#.####.#.##########.#.####.#",
    "#..........................#",
    "############################"
};

vector<string> MAP_HARD = {
    "############################",
    "#.#...#...#..##..#...#...#.#",
    "#.###.###.##.##.##.###.###.#",
    "#o#.....#....##....#.....#o#",
    "###.###.####.##.####.###.###",
    "#...#..................#...#",
    "#.###.##.##########.##.###.#",
    "#.###.##.##########.##.###.#",
    "#.....##.....##.....##.....#",
    "#####.######.##.######.#####",
    "    #.#...#..##..#...#.#    ",
    "#####.#.#....##....#.#.#####",
    "    #.#.#.###--###.#.#.#    ",
    "#####.#.#.#      #.#.#.#####",
    ".......#..#      #..#.......",
    "#####.###.#      #.###.#####",
    "    #.....########.....#    ",
    "#####.###..........###.#####",
    "    #.#...########...#.#    ",
    "#####.###.########.###.#####",
    "#............##............#",
    "#.##########.##.##########.#",
    "#.#...#......##......#...#.#",
    "#o#.###.####.##.####.###.#o#",
    "###.###.#..........#.###.###",
    "#.......#.########.#.......#",
    "#.#######.#......#.#.#######",
    "#.#######.########.#######.#",
    "#..........................#",
    "#..........................#",
    "############################"
};

const vector<string>* currentMap = &MAP_MEDIUM; 

//stores coordinates of the map 
struct Point {
    int x; //coulmn
    int y; //row
    //operator overloading for point comparison 
    bool operator==(const Point& other) const { return x == other.x && y == other.y; }
    bool operator!=(const Point& other) const { return !(*this == other); }
};

//har point ki unique integer value generate krne k liye  
struct PointHash {
    size_t operator()(const Point& p) const {
        return hash<int>()(p.x) ^ (hash<int>()(p.y) << 1);
    }
};

//vector to grid conversion - map jo screen pr dikhega - SFML
Point toGrid(sf::Vector2f pos) {
    return { static_cast<int>(pos.x / TILE_SIZE), static_cast<int>(pos.y / TILE_SIZE) };
}

// check krne k liye k next position walkable hai ya nahi
bool isWalkable(int x, int y) {
    if (y < 0 || y >= currentMap->size()) return false;
    if (x < 0 || x >= (*currentMap)[y].size()) return false;
    
    char tile = (*currentMap)[y][x];
    return tile != WALL && tile != GATE;
}

// ghost movement k liye BFS algorithm
Direction getNextStepBFS(Point start, Point target) {
    if (start == target) return Direction::None;

    queue<Point> frontier;
    frontier.push(start);

    unordered_map<Point, Point, PointHash> cameFrom;
    cameFrom[start] = start;
    
    bool found = false;

    while (!frontier.empty()) {
        Point current = frontier.front();
        frontier.pop();

        if (current == target) {
            found = true;
            break;
        }
        
        Point neighbors[4] = { {0, -1}, {0, 1}, {-1, 0}, {1, 0} };
        for (auto& n : neighbors) {
            Point next = { current.x + n.x, current.y + n.y };
            if (isWalkable(next.x, next.y) && cameFrom.find(next) == cameFrom.end()) {
                frontier.push(next);
                cameFrom[next] = current;
            }
        }
    }

    if (!found) return Direction::None;

    Point curr = target;
    while (cameFrom[curr] != start) {
        curr = cameFrom[curr];
    }

    //move the ghost acc
    if (curr.x > start.x) return Direction::Right;
    if (curr.x < start.x) return Direction::Left;
    if (curr.y > start.y) return Direction::Down;
    if (curr.y < start.y) return Direction::Up;

    return Direction::None;
}

//blueprint for visual effects 
struct Particle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    float lifetime;
    sf::Color color;
};

// ------------------------------------------------------------------
// ENTITIES: blueprint for every moving character
// ------------------------------------------------------------------

class Entity {
public:
    sf::Vector2f position;
    float speed;
    Direction currentDir;
    Direction nextDir;
    sf::Color color;
    sf::Vector2f startPos;
    
    float mouthOpen = 0.f;
    bool mouthClosing = true; 

    Entity(int startX, int startY, float s, sf::Color c) 
        : speed(s), currentDir(Direction::None), nextDir(Direction::None), color(c) {
        startPos = { static_cast<float>(startX * TILE_SIZE + TILE_SIZE/2), 
        static_cast<float>(startY * TILE_SIZE + TILE_SIZE/2) };
        position = startPos;
    }

    void resetPosition() {
        position = startPos;
        currentDir = Direction::None;
        nextDir = Direction::None;
    }

    virtual void update(float dt) {
        if (mouthClosing) {
            mouthOpen += dt * 5.f;
            if (mouthOpen > 1.f) { mouthOpen = 1.f; mouthClosing = false; }
        } else {
            mouthOpen -= dt * 5.f;
            if (mouthOpen < 0.f) { mouthOpen = 0.f; mouthClosing = true; }
        }

        if (nextDir != Direction::None && nextDir != currentDir) {
            if (canMove(nextDir)) {
                centerOnTile();
                currentDir = nextDir;
                nextDir = Direction::None;
            }
        }

        if (canMove(currentDir)) {
            sf::Vector2f movement(0.f, 0.f);
            switch (currentDir) {
                case Direction::Up:    movement.y = -speed * dt; break;
                case Direction::Down:  movement.y = speed * dt; break;
                case Direction::Left:  movement.x = -speed * dt; break;
                case Direction::Right: movement.x = speed * dt; break;
                default: break;
            }
            position += movement;
        } else {
            centerOnTile();
        }
        if (position.x < 0) position.x = 28 * TILE_SIZE;
        if (position.x > 28 * TILE_SIZE) position.x = 0;
    }

    void draw(sf::RenderWindow& window) {
        if (color == sf::Color::Yellow) {
            // PAC-MAN
            float size = TILE_SIZE - 4.0f;
            sf::RectangleShape shape({size, size});
            shape.setOrigin({size / 2.0f, size / 2.0f});
            shape.setPosition(position);
            shape.setFillColor(color);
            window.draw(shape);

            // Animated Mouth 
            float mSize = (size / 2.0f) * (0.5f + mouthOpen * 0.5f);
            sf::RectangleShape mouth({mSize, mSize});
            mouth.setFillColor(sf::Color::Black);
            mouth.setOrigin({mSize / 2.0f, mSize / 2.0f});
            
            sf::Vector2f mouthOffset(0.f, 0.f);
            if (currentDir == Direction::Right) mouthOffset = {size / 3.5f, 0.f};
            else if (currentDir == Direction::Left) mouthOffset = {-size / 3.5f, 0.f};
            else if (currentDir == Direction::Up) mouthOffset = {0.f, -size / 3.5f};
            else if (currentDir == Direction::Down) mouthOffset = {0.f, size / 3.5f};
            
            mouth.setPosition(position + mouthOffset);
            window.draw(mouth);
        } 
        else {
            // GHOST
            sf::CircleShape shape(TILE_SIZE / 2.0f - 2);
            shape.setOrigin({ shape.getRadius(), shape.getRadius() });
            shape.setPosition(position);
            shape.setFillColor(color);
            window.draw(shape);

            // Eyes
            sf::CircleShape eye(3.f);
            eye.setFillColor(sf::Color::White);
            
            // Pupil
            sf::CircleShape pupil(1.5f);
            pupil.setFillColor(sf::Color::Blue);

            // Eye Offset logic based on direction
            sf::Vector2f lookDir(0.f, 0.f);
            if (currentDir == Direction::Up) lookDir = {0.f, -3.f};
            else if (currentDir == Direction::Down) lookDir = {0.f, 3.f};
            else if (currentDir == Direction::Left) lookDir = {-3.f, 0.f};
            else if (currentDir == Direction::Right) lookDir = {3.f, 0.f};

            // Left Eye
            eye.setPosition(position + sf::Vector2f(-6.f, -6.f));
            pupil.setPosition(eye.getPosition() + lookDir);
            window.draw(eye);
            window.draw(pupil);

            // Right Eye
            eye.setPosition(position + sf::Vector2f(2.f, -6.f));
            pupil.setPosition(eye.getPosition() + lookDir);
            window.draw(eye);
            window.draw(pupil);
        }
    }

    bool canMove(Direction dir) {
        Point gridPos = toGrid(position);
        int nextX = gridPos.x;
        int nextY = gridPos.y;
        int centerX = gridPos.x * TILE_SIZE + TILE_SIZE / 2;
        int centerY = gridPos.y * TILE_SIZE + TILE_SIZE / 2;
        
        if (abs(position.x - centerX) > 5 || abs(position.y - centerY) > 5) {
            if (dir != currentDir && currentDir != Direction::None) return false;
        }

        switch (dir) {
            case Direction::Up:    nextY--; break;
            case Direction::Down:  nextY++; break;
            case Direction::Left:  nextX--; break;
            case Direction::Right: nextX++; break;
            default: return false;
        }
        return isWalkable(nextX, nextY);
    }

    void centerOnTile() {
        Point grid = toGrid(position);
        position.x = grid.x * TILE_SIZE + TILE_SIZE / 2.f;
        position.y = grid.y * TILE_SIZE + TILE_SIZE / 2.f;
    }
    
    sf::FloatRect getBounds() {
        return sf::FloatRect({position.x - 10, position.y - 10}, {20, 20});
    }
};


// ------------------------------------------------------------------
// GHOST CLASS
// ------------------------------------------------------------------
class Ghost : public Entity {
public:
    enum Behavior { Chase, Scatter, Frightened };
    Behavior state;
    float stateTimer;

    Ghost(int x, int y, sf::Color c) : Entity(x, y, GHOST_SPEED, c), state(Scatter), stateTimer(0) {}

    void updateAI(float dt, sf::Vector2f pacmanPos) {
        stateTimer += dt;
        if (state == Scatter && stateTimer > 7.0f) { state = Chase; stateTimer = 0; }
        else if (state == Chase && stateTimer > 20.0f) { state = Scatter; stateTimer = 0; }

        Point gridPos = toGrid(position);
        int centerX = gridPos.x * TILE_SIZE + TILE_SIZE / 2;
        int centerY = gridPos.y * TILE_SIZE + TILE_SIZE / 2;

        if (abs(position.x - centerX) < 2.0f && abs(position.y - centerY) < 2.0f) {
            Point target = toGrid(pacmanPos);
            if (state == Scatter) {
                if (color == sf::Color::Red) target = {26, 1};
                else if (color == sf::Color::Magenta) target = {1, 1};
                else if (color == sf::Color::Cyan) target = {26, 29};
                else target = {1, 29};
            }
            
            Direction bestDir = getNextStepBFS(gridPos, target);
            if (bestDir != Direction::None) nextDir = bestDir;
            else {
                 int r = rand() % 4;
                 if (r==0) nextDir = Direction::Up;
                 else if (r==1) nextDir = Direction::Down;
                 else if (r==2) nextDir = Direction::Left;
                 else nextDir = Direction::Right;
            }
        }
        Entity::update(dt);
    }
};

// ------------------------------------------------------------------
// GAME CLASS
// ------------------------------------------------------------------
class Game {
private:
    sf::RenderWindow window;
    GameState currentState;
    
    int score;
    int lives;
    string playerName;
    map<string, int> leaderboardData;

    sf::Font font;
    
    // TEXT OBJECTS
    sf::Text scoreText;
    sf::Text mainText;
    sf::Text nameInputText;
    sf::Text leaderboardText;
    sf::Text livesText; 
    Entity* pacman;
    vector<Ghost*> ghosts;
    vector<sf::Vector2f> pellets;
    vector<sf::Vector2f> powerups;
    list<Particle> particles;
    set<int> clearedRows; 

    float getReadyTimer;

public:
    Game() : 
        window(sf::VideoMode({700u, 850u}), "SFML 3.0 Pac-Man Ultimate"),
        scoreText(font),
        mainText(font),
        nameInputText(font),
        leaderboardText(font),
        livesText(font), 
        currentState(GameState::StartScreen),
        score(0), 
        lives(3),
        playerName(""),
        getReadyTimer(0.f)
    {
        window.setFramerateLimit(60);
        pacman = nullptr;

        loadLeaderboard();

        if (!font.openFromFile("C:/Windows/Fonts/arial.ttf")) {
            cerr << "Error loading font" << endl;
        }

        // --- TEXT COLORS ---
        scoreText.setCharacterSize(20);
        scoreText.setFillColor(sf::Color::Cyan); 
        scoreText.setPosition({10.f, 810.f});

        livesText.setCharacterSize(20);
        livesText.setFillColor(sf::Color::Magenta);
        livesText.setPosition({550.f, 810.f}); 

        mainText.setCharacterSize(40);
        mainText.setFillColor(sf::Color(255, 215, 0)); 
        mainText.setStyle(sf::Text::Bold);
        
        nameInputText.setCharacterSize(30);
        nameInputText.setFillColor(sf::Color::Green);
        nameInputText.setPosition({100.f, 400.f});

        leaderboardText.setCharacterSize(20);
        leaderboardText.setFillColor(sf::Color::White);
        leaderboardText.setPosition({50.f, 100.f});
    }

    ~Game() {
        delete pacman;
        for (auto g : ghosts) delete g;
    }

    //file handling 
    void loadLeaderboard() {
        leaderboardData.clear();
        ifstream inFile("leaderboard.txt");
        if (inFile.is_open()) {
            string n;
            int s;
            while (inFile >> n >> s) {
                if (leaderboardData.find(n) == leaderboardData.end() || s > leaderboardData[n]) {
                    leaderboardData[n] = s;
                }
            }
            inFile.close();
        }
    }

    void saveLeaderboard() {
        if (!playerName.empty() && score > 0) {
            if (leaderboardData.find(playerName) == leaderboardData.end() || score > leaderboardData[playerName]) {
                leaderboardData[playerName] = score;
            }
        }

        ofstream outFile("leaderboard.txt");
        if (outFile.is_open()) {
            for (const auto& pair : leaderboardData) {
                outFile << pair.first << " " << pair.second << "\n";
            }
            outFile.close();
        }
    }

    void spawnParticles(sf::Vector2f pos, sf::Color color) {
        for (int i = 0; i < 10; ++i) {
            float angle = (rand() % 360) * 3.14159f / 180.f;
            float speed = (rand() % 50 + 50.f);
            particles.push_back({
                pos,
                {cos(angle) * speed, sin(angle) * speed},
                1.0f, 
                color
            });
        }
    }

    void resetLevel() {
        pellets.clear();
        powerups.clear();
        for (auto g : ghosts) delete g;
        ghosts.clear();
        particles.clear();

        for (size_t y = 0; y < currentMap->size(); y++) {
            for (size_t x = 0; x < (*currentMap)[y].size(); x++) {
                char tile = (*currentMap)[y][x];
                if (tile == PELLET) pellets.push_back({x * (float)TILE_SIZE + TILE_SIZE/2, y * (float)TILE_SIZE + TILE_SIZE/2});
                else if (tile == POWER) powerups.push_back({x * (float)TILE_SIZE + TILE_SIZE/2, y * (float)TILE_SIZE + TILE_SIZE/2});
            }
        }

        if (pacman) delete pacman;
        pacman = new Entity(14, 23, PACMAN_SPEED, sf::Color::Yellow);
        
        ghosts.push_back(new Ghost(13, 11, sf::Color::Red));
        ghosts.push_back(new Ghost(14, 11, sf::Color::Magenta));
        ghosts.push_back(new Ghost(13, 12, sf::Color::Cyan));
        ghosts.push_back(new Ghost(14, 12, sf::Color(255, 184, 82)));
    }

    void resetPositions() {
        if (pacman) pacman->resetPosition();
        for (auto g : ghosts) g->resetPosition();
        particles.clear();
    }

    //handling keyboard keys
    void handleInput() {
        while (const optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            
            if (const auto* textEvent = event->getIf<sf::Event::TextEntered>()) {
                if (currentState == GameState::StartScreen) {
                    if (textEvent->unicode == '\b') { 
                        if (!playerName.empty()) playerName.pop_back();
                    }
                    else if (textEvent->unicode < 128 && textEvent->unicode > 31) {
                        if (playerName.length() < 12) 
                            playerName += static_cast<char>(textEvent->unicode);
                    }
                }
            }

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == Key::Escape) window.close();
                
                if (currentState == GameState::GetReady) {
                    if (keyPressed->code == Key::Enter) {
                        currentState = GameState::Playing;
                    }
                }
                else if (currentState == GameState::StartScreen) {
                    if (keyPressed->code == Key::Enter && !playerName.empty()) {
                        currentState = GameState::DifficultySelect; 
                    }
                    if (keyPressed->code == Key::L) {
                        currentState = GameState::Leaderboard; 
                    }
                }
                else if (currentState == GameState::DifficultySelect) {
                    if (keyPressed->code == Key::Num1 || keyPressed->code == Key::Numpad1) {
                        currentMap = &MAP_EASY;
                        resetLevel();
                        currentState = GameState::GetReady;
                    }
                    else if (keyPressed->code == Key::Num2 || keyPressed->code == Key::Numpad2) {
                        currentMap = &MAP_MEDIUM;
                        resetLevel();
                        currentState = GameState::GetReady;
                    }
                    else if (keyPressed->code == Key::Num3 || keyPressed->code == Key::Numpad3) {
                        currentMap = &MAP_HARD;
                        resetLevel();
                        currentState = GameState::GetReady;
                    }
                }
                else if (currentState == GameState::GameOver || currentState == GameState::Win) {
                    if (keyPressed->code == Key::Enter) {
                        saveLeaderboard();
                        currentState = GameState::Leaderboard;
                    }
                }
                else if (currentState == GameState::Leaderboard) {
                    if (keyPressed->code == Key::Enter) {
                        score = 0;
                        lives = 3;
                        playerName = "";
                        currentState = GameState::StartScreen;
                        currentMap = &MAP_MEDIUM;
                    }
                }
                else if (currentState == GameState::Playing) {
                    if (keyPressed->code == Key::Up || keyPressed->code == Key::W) pacman->nextDir = Direction::Up;
                    if (keyPressed->code == Key::Down || keyPressed->code == Key::S) pacman->nextDir = Direction::Down;
                    if (keyPressed->code == Key::Left || keyPressed->code == Key::A) pacman->nextDir = Direction::Left;
                    if (keyPressed->code == Key::Right || keyPressed->code == Key::D) pacman->nextDir = Direction::Right;
                }
            }
        }
    }

    void update(float dt) {
        if (currentState == GameState::GetReady) return;
        if (currentState != GameState::Playing) return;

        for (auto it = particles.begin(); it != particles.end();) {
            it->lifetime -= dt * 2.0f;
            it->position += it->velocity * dt;
            if (it->lifetime <= 0) it = particles.erase(it);
            else ++it;
        }
        

        if (pacman) pacman->update(dt);

        for (auto& ghost : ghosts) {
            if (pacman) {
                ghost->updateAI(dt, pacman->position);
                if (pacman->getBounds().findIntersection(ghost->getBounds())) {
                    lives--;
                    spawnParticles(pacman->position, sf::Color::Red);
                    
                    if (lives <= 0) {
                        currentState = GameState::GameOver;
                        saveLeaderboard();
                    } else {
                        resetPositions();
                        currentState = GameState::GetReady; 
                    }
                }
            }
        }

        auto it = remove_if(pellets.begin(), pellets.end(), [&](const sf::Vector2f& p) {
            if (pacman && abs(pacman->position.x - p.x) < 10 && abs(pacman->position.y - p.y) < 10) {
                score += 10;
                return true;
            }
            return false;
        });
        if (it != pellets.end()) pellets.erase(it, pellets.end());

        auto pit = remove_if(powerups.begin(), powerups.end(), [&](const sf::Vector2f& p) {
            if (pacman && abs(pacman->position.x - p.x) < 10 && abs(pacman->position.y - p.y) < 10) {
                score += 50;
                spawnParticles(p, sf::Color::Yellow);
                return true;
            }
            return false;
        });
        if (pit != powerups.end()) powerups.erase(pit, powerups.end());

        if (pellets.empty() && powerups.empty()) {
            currentState = GameState::Win;
            saveLeaderboard();
        }

        scoreText.setString("Player: " + (playerName.empty() ? "Unknown" : playerName) + " | Score: " + to_string(score));
        livesText.setString("Lives: " + to_string(lives)); 
    }

    void render() {
        window.clear(sf::Color(20, 20, 30));

        if (currentState == GameState::StartScreen) {
            sf::Text title(font);
            title.setString("PAC-MAN");
            title.setCharacterSize(80);
            title.setFillColor(sf::Color::Yellow);
            title.setStyle(sf::Text::Bold);
            sf::FloatRect b = title.getLocalBounds();
            title.setPosition({(700.f - b.size.x)/2.f, 100.f});
            window.draw(title);

            sf::Text enterName(font);
            enterName.setString("ENTER PLAYER NAME:");
            enterName.setCharacterSize(25);
            enterName.setFillColor(sf::Color::Cyan);
            enterName.setPosition({150.f, 300.f});
            window.draw(enterName);

            sf::Text nameText(font);
            nameText.setString(playerName + "_");
            nameText.setCharacterSize(40);
            nameText.setFillColor(sf::Color::White);
            nameText.setPosition({150.f, 340.f});
            window.draw(nameText);

            sf::Text help(font);
            help.setString("Press ENTER to Start Game\nPress L to View Leaderboard");
            help.setCharacterSize(20);
            help.setFillColor(sf::Color(150, 150, 150));
            help.setPosition({150.f, 500.f});
            window.draw(help);
        }
        else if (currentState == GameState::DifficultySelect) {
            sf::Text title(font);
            title.setString("SELECT DIFFICULTY");
            title.setCharacterSize(50);
            title.setFillColor(sf::Color::White);
            title.setStyle(sf::Text::Bold);
            sf::FloatRect b = title.getLocalBounds();
            title.setPosition({(700.f - b.size.x)/2.f, 100.f});
            window.draw(title);

            sf::Text easy(font);
            easy.setString("1. EASY (Open Map)");
            easy.setCharacterSize(30);
            easy.setFillColor(sf::Color::Green);
            easy.setPosition({180.f, 300.f});
            window.draw(easy);

            sf::Text med(font);
            med.setString("2. MEDIUM (Classic)");
            med.setCharacterSize(30);
            med.setFillColor(sf::Color::Yellow);
            med.setPosition({180.f, 400.f});
            window.draw(med);

            sf::Text hard(font);
            hard.setString("3. HARD (Maze)");
            hard.setCharacterSize(30);
            hard.setFillColor(sf::Color::Red);
            hard.setPosition({180.f, 500.f});
            window.draw(hard);
        }
        else if (currentState == GameState::Leaderboard) {
            sf::Text titleText(font);
            titleText.setString("LEADERBOARD");
            titleText.setCharacterSize(50);
            titleText.setFillColor(sf::Color::Yellow);
            titleText.setStyle(sf::Text::Bold);
            sf::FloatRect titleBounds = titleText.getLocalBounds();
            titleText.setPosition({(700.f - titleBounds.size.x) / 2.f, 50.f});
            window.draw(titleText);

            sf::Text headerText(font);
            headerText.setString("RANK   NAME          SCORE");
            headerText.setCharacterSize(25);
            headerText.setFillColor(sf::Color::Cyan);
            headerText.setPosition({100.f, 150.f});
            window.draw(headerText);

            struct Entry { string name; int score; };
            vector<Entry> sortedList;
            for(auto const& [key, val] : leaderboardData) {
                sortedList.push_back({key, val});
            }
            sort(sortedList.begin(), sortedList.end(), [](const Entry& a, const Entry& b) {
                return a.score > b.score;
            });

            int rank = 1;
            float yPos = 200.f;
            for (const auto& p : sortedList) {
                if (rank > 10) break;
                
                string rankStr = to_string(rank) + ".";
                if (rank < 10) rankStr += " ";

                sf::Text entryText(font);
                entryText.setString(rankStr + "    " + p.name);
                entryText.setCharacterSize(20);
                entryText.setFillColor(sf::Color::White);
                entryText.setPosition({100.f, yPos});
                window.draw(entryText);

                sf::Text scoreValText(font);
                scoreValText.setString(to_string(p.score));
                scoreValText.setCharacterSize(20);
                scoreValText.setFillColor(sf::Color::Magenta);
                scoreValText.setPosition({450.f, yPos});
                window.draw(scoreValText);

                yPos += 35.f;
                rank++;
            }

            sf::Text footerText(font);
            footerText.setString("Press ENTER to Restart");
            footerText.setCharacterSize(20);
            footerText.setFillColor(sf::Color::Green);
            sf::FloatRect footerBounds = footerText.getLocalBounds();
            footerText.setPosition({(700.f - footerBounds.size.x) / 2.f, 750.f});
            
            static sf::Clock blinkClock;
            if (static_cast<int>(blinkClock.getElapsedTime().asSeconds() * 2) % 2 == 0) {
                 window.draw(footerText);
            }
        }
        else {
            // GAMEPLAY or GET READY RENDERING
            window.clear(sf::Color::Black);
            sf::RectangleShape wallRect({(float)TILE_SIZE, (float)TILE_SIZE});
            wallRect.setFillColor(sf::Color(33, 33, 222));

            for (size_t y = 0; y < currentMap->size(); y++) {
                for (size_t x = 0; x < (*currentMap)[y].size(); x++) {
                    char tile = (*currentMap)[y][x];
                    if (tile == WALL) {
                        wallRect.setPosition({x * (float)TILE_SIZE, y * (float)TILE_SIZE});
                        window.draw(wallRect);
                    } else if (tile == GATE) {
                        wallRect.setFillColor(sf::Color(255, 182, 255));
                        wallRect.setPosition({x * (float)TILE_SIZE, y * (float)TILE_SIZE + 10});
                        wallRect.setSize({(float)TILE_SIZE, (float)TILE_SIZE/4});
                        window.draw(wallRect);
                        wallRect.setSize({(float)TILE_SIZE, (float)TILE_SIZE});
                        wallRect.setFillColor(sf::Color(33, 33, 222));
                    }
                }
            }

            sf::CircleShape pelletShape(3);
            pelletShape.setFillColor(sf::Color(255, 184, 174));
            for (const auto& p : pellets) {
                pelletShape.setPosition({p.x - 3, p.y - 3});
                window.draw(pelletShape);
            }

            sf::CircleShape powerShape(8);
            powerShape.setFillColor(sf::Color(255, 184, 174));
            for (const auto& p : powerups) {
                powerShape.setPosition({p.x - 8, p.y - 8});
                window.draw(powerShape);
            }

            sf::CircleShape particleShape(2);
            for (const auto& part : particles) {
                particleShape.setPosition(part.position);
                sf::Color c = part.color;
                c.a = static_cast<uint8_t>(max(0.f, min(255.f, part.lifetime * 255.f)));
                particleShape.setFillColor(c);
                window.draw(particleShape);
            }

            if (pacman) pacman->draw(window);
            for (auto& g : ghosts) g->draw(window);

            window.draw(scoreText);
            window.draw(livesText);

            // OVERLAY STATES
            if (currentState == GameState::GetReady) {
                mainText.setString("GET READY!\n\nLives: " + to_string(lives) + "\n\nPress ENTER to Start");
                mainText.setFillColor(sf::Color::Cyan);
                sf::FloatRect b = mainText.getLocalBounds();
                mainText.setPosition({(700.f - b.size.x)/2.f, 300.f});
                window.draw(mainText);
            } 
            else if (currentState == GameState::GameOver) {
                mainText.setString("GAME OVER\nPress ENTER");
                mainText.setFillColor(sf::Color::Red);
                sf::FloatRect b = mainText.getLocalBounds();
                mainText.setPosition({(700.f - b.size.x)/2.f, 350.f});
                window.draw(mainText);
            } else if (currentState == GameState::Win) {
                mainText.setString("YOU WIN!\nPress ENTER");
                mainText.setFillColor(sf::Color::Green);
                sf::FloatRect b = mainText.getLocalBounds();
                mainText.setPosition({(700.f - b.size.x)/2.f, 350.f});
                window.draw(mainText);
            }
        }

        window.display();
    }

    void run() {
        sf::Clock clock;
        while (window.isOpen()) {
            float dt = clock.restart().asSeconds();
            handleInput();
            update(dt);
            render();
        }
    }
}; 

int main() {
    srand(static_cast<unsigned>(time(nullptr)));
    Game game;
    game.run();
    return 0;
} 
