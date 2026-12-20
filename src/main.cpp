// 1stS Project | Air University Islamabad | BS Software Engineering
// Tetris | Muhammad Taha Yousaf and M. Ali Abbasi

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <cmath>

using namespace std;
using namespace sf;

const int WIDTH = 10;
const int HEIGHT = 20;
const int TILE_SIZE = 30;
const int WINDOW_WIDTH = 900;
const int WINDOW_HEIGHT = 700;

enum GameState { MENU, PLAYING, PAUSED, GAME_OVER, HIGH_SCORES, HELP, CREDITS };


struct Particle {
    Vector2f position;
    Vector2f velocity;
    Color color;
    float lifetime;         // Particle system for effects
    float maxLifetime;
    float size;
    float rotation;
    float rotSpeed;
};

struct AudioBar {
    float height;
    float targetHeight;
    float x;
    Color color;
};

struct Star {
    Vector2f position;
    float size;
    float brightness;
    float twinkleSpeed;
};

struct BackgroundBlock {
    Vector2f position;
    int type;
    float rotation;
    float rotSpeed;
    float scale;
    float alpha;
};

vector<Particle> particles;
vector<AudioBar> audioBars;
vector<Star> stars;
vector<BackgroundBlock> backgroundBlocks;
bool audioVisualsEnabled = true;

int shapes[7][4][4] = {
    {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}},
    {{1,1,0,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}},
    {{0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},
    {{0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}},
    {{1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
    {{1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},
    {{0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}}
};

Color colors[7] = {
    Color(0, 255, 255),      // Cyan
    Color(255, 255, 0),      // Yellow
    Color(180, 0, 255),      // Purple
    Color(0, 255, 0),        // Green
    Color(255, 0, 0),        // Red
    Color(255, 170, 0),      // Orange
    Color(0, 150, 255)       // Blue
};

vector<vector<int>> grid(HEIGHT, vector<int>(WIDTH, -1));
vector<int> highScores(10, 0);

struct Tetromino {
    int shape[4][4];
    int x, y, type;
    Color color;

    Tetromino(int t = -1) {
        // FIXED: Added bounds checking
        if (t == -1 || t < 0 || t >= 7) {
            type = -1;
            x = WIDTH / 2 - 2;
            y = 0;
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    shape[i][j] = 0;
            color = Color::White;
            return;
        }

        type = t;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                shape[i][j] = shapes[type][i][j];
        x = WIDTH / 2 - 2;
        y = 0;
        color = colors[type];
    }


    bool isValid() const {
        return type >= 0 && type < 7;
    }
};

int score = 0;
int level = 1;
int linesCleared = 0;
Clock levelTimer;
int nonInteractiveRows = 0;
Tetromino holdPiece(-1);
Tetromino nextPiece(-1);
bool canHold = true;
Clock animationClock;


Music backgroundMusic;         // Music

void initializeStars() {
    stars.clear();
    for (int i = 0; i < 150; i++) {
        Star star;
        star.position = Vector2f(rand() % WINDOW_WIDTH, rand() % WINDOW_HEIGHT);
        star.size = 1.0f + (rand() % 3);
        star.brightness = 0.3f + (rand() % 70) / 100.0f;
        star.twinkleSpeed = 0.5f + (rand() % 30) / 10.0f;
        stars.push_back(star);
    }
}

void initializeBackgroundBlocks() {
    backgroundBlocks.clear();
    for (int i = 0; i < 30; i++) {
        BackgroundBlock block;
        block.position = Vector2f(rand() % WINDOW_WIDTH, rand() % WINDOW_HEIGHT);
        block.type = rand() % 7;
        block.rotation = rand() % 360;
        block.rotSpeed = (rand() % 20 - 10) / 10.0f;
        block.scale = 0.5f + (rand() % 70) / 100.0f;
        block.alpha = 40 + rand() % 60;
        backgroundBlocks.push_back(block);
    }
}

void initializeAudioBars() {
    audioBars.clear();
    int numBars = 60;
    for (int i = 0; i < numBars; i++) {
        AudioBar bar;
        bar.x = i * (WINDOW_WIDTH / (float)numBars);
        bar.height = 0;
        bar.targetHeight = 0;
        float hue = (i / (float)numBars) * 360;
        int r = 255 * (0.5 + 0.5 * sin(hue * 3.14159 / 180));
        int g = 255 * (0.5 + 0.5 * sin((hue + 120) * 3.14159 / 180));
        int b = 255 * (0.5 + 0.5 * sin((hue + 240) * 3.14159 / 180));
        bar.color = Color(r, g, b, 200);
        audioBars.push_back(bar);
    }
}

void updateStars(float dt) {
    float time = animationClock.getElapsedTime().asSeconds();
    for (auto& star : stars) {
        star.brightness = 0.3f + 0.7f * (sin(time * star.twinkleSpeed) * 0.5f + 0.5f);
    }
}

void updateBackgroundBlocks(float dt) {
    for (auto& block : backgroundBlocks) {
        block.rotation += block.rotSpeed * dt * 20;
        if (block.rotation > 360) block.rotation -= 360;
        if (block.rotation < 0) block.rotation += 360;
    }
}

void drawStars(RenderWindow& window) {
    for (const auto& star : stars) {
        CircleShape starShape(star.size);
        starShape.setPosition(star.position);
        starShape.setFillColor(Color(255, 255, 255, 255 * star.brightness));
        window.draw(starShape);
    }
}

void drawBackgroundBlocks(RenderWindow& window) {
    for (const auto& block : backgroundBlocks) {
        Transform transform;
        transform.translate(block.position);
        transform.rotate(block.rotation, 60, 60);

        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                if (shapes[block.type][i][j]) {
                    RectangleShape tile(Vector2f(TILE_SIZE * block.scale - 1, TILE_SIZE * block.scale - 1));
                    tile.setPosition(j * TILE_SIZE * block.scale, i * TILE_SIZE * block.scale);
                    Color blockColor = colors[block.type];
                    blockColor.a = block.alpha;
                    tile.setFillColor(blockColor);
                    tile.setOutlineThickness(1);
                    Color outlineColor = blockColor;
                    outlineColor.a = block.alpha * 1.5;
                    tile.setOutlineColor(outlineColor);
                    window.draw(tile, transform);
                }
            }
        }
    }
}

void updateAudioBars(float dt) {
    float time = animationClock.getElapsedTime().asSeconds();
    for (size_t i = 0; i < audioBars.size(); i++) {
        float bassFreq = sin(time * 2 + i * 0.1) * 0.5 + 0.5;
        float midFreq = sin(time * 4 + i * 0.15) * 0.3 + 0.3;
        float highFreq = sin(time * 8 + i * 0.2) * 0.2;

        audioBars[i].targetHeight = (bassFreq + midFreq + highFreq) * 250;
        audioBars[i].height += (audioBars[i].targetHeight - audioBars[i].height) * dt * 8;
    }
}

void drawAudioBars(RenderWindow& window) {
    if (!audioVisualsEnabled) return;

    for (const auto& bar : audioBars) {
        RectangleShape rect(Vector2f(WINDOW_WIDTH / audioBars.size() - 2, bar.height));
        rect.setPosition(bar.x, WINDOW_HEIGHT - bar.height);
        rect.setFillColor(bar.color);
        window.draw(rect);

        RectangleShape glow(Vector2f(WINDOW_WIDTH / audioBars.size() - 2, bar.height + 10));
        glow.setPosition(bar.x, WINDOW_HEIGHT - bar.height - 5);
        Color glowColor = bar.color;
        glowColor.a = 50;
        glow.setFillColor(glowColor);
        window.draw(glow);
    }
}

void createLineParticles(int row) {
    for (int i = 0; i < 80; i++) {
        Particle p;
        p.position = Vector2f(300 + rand() % (WIDTH * TILE_SIZE), 50 + row * TILE_SIZE);
        float angle = (rand() % 360) * 3.14159f / 180.0f;
        float speed = 150 + rand() % 200;
        p.velocity = Vector2f(cos(angle) * speed, sin(angle) * speed);
        p.color = colors[rand() % 7];
        p.color.a = 255;
        p.lifetime = 0;
        p.maxLifetime = 1.5f + (rand() % 100) / 100.0f;
        p.size = 3 + rand() % 8;
        p.rotation = rand() % 360;
        p.rotSpeed = (rand() % 300 - 150) / 10.0f;
        particles.push_back(p);
    }
}

void createBackgroundParticles() {
    if (particles.size() < 150 && rand() % 3 == 0) {
        Particle p;
        p.position = Vector2f(rand() % WINDOW_WIDTH, WINDOW_HEIGHT + 10);
        p.velocity = Vector2f((rand() % 60 - 30) / 10.0f, -60 - rand() % 120);
        int colorChoice = rand() % 3;
        if (colorChoice == 0) p.color = Color(100, 150, 255, 120);
        else if (colorChoice == 1) p.color = Color(200, 100, 255, 120);
        else p.color = Color(100, 255, 200, 120);
        p.lifetime = 0;
        p.maxLifetime = 6.0f;
        p.size = 2 + rand() % 4;
        p.rotation = 0;
        p.rotSpeed = (rand() % 100 - 50) / 10.0f;
        particles.push_back(p);
    }
}

void updateParticles(float dt) {
    for (auto it = particles.begin(); it != particles.end();) {
        it->lifetime += dt;
        it->position += it->velocity * dt;
        it->rotation += it->rotSpeed * dt;
        it->velocity.y += 200 * dt;

        float alpha = 255 * (1 - it->lifetime / it->maxLifetime);
        it->color.a = max(0.0f, alpha);

        if (it->lifetime >= it->maxLifetime) {
            it = particles.erase(it);
        }
        else {
            ++it;
        }
    }
}

void drawParticles(RenderWindow& window) {
    for (const auto& p : particles) {
        CircleShape circle(p.size);
        circle.setPosition(p.position);
        circle.setFillColor(p.color);
        circle.setRotation(p.rotation);
        window.draw(circle);
    }
}


bool canMove(Tetromino& t, int dx, int dy) {            // FIXED: Improved bounds checking

    if (!t.isValid()) return false;         // FIXED: Check if piece is valid first

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (t.shape[i][j]) {
                int nx = t.x + j + dx;
                int ny = t.y + i + dy;


                if (nx < 0 || nx >= WIDTH || ny >= HEIGHT)      // FIXED: Check bounds before array access
                    return false;


                if (ny >= 0 && ny < HEIGHT - nonInteractiveRows) {      // FIXED: Only access grid if within valid range
                    if (grid[ny][nx] != -1)
                        return false;
                }
            }
        }
    }
    return true;
}

void rotate(Tetromino& t) {
    if (t.type == 1 || !t.isValid()) return;

    int temp[4][4] = { 0 };
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            temp[j][3 - i] = t.shape[i][j];

    Tetromino test = t;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            test.shape[i][j] = temp[i][j];

    if (canMove(test, 0, 0)) t = test;
    else if (canMove(test, -1, 0)) { test.x--; t = test; }
    else if (canMove(test, 1, 0)) { test.x++; t = test; }
}

void place(Tetromino& t) {
    // FIXED: Validate piece type before placing
    if (!t.isValid()) return;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (t.shape[i][j] && t.y + i >= 0 && t.y + i < HEIGHT && t.x + j >= 0 && t.x + j < WIDTH) {
                grid[t.y + i][t.x + j] = t.type;
            }
        }
    }
}

int clearRows() {
    int cleared = 0;
    for (int i = HEIGHT - 1; i >= nonInteractiveRows; i--) {
        bool full = true;
        for (int j = 0; j < WIDTH; j++)
            if (grid[i][j] == -1) { full = false; break; }
        if (full) {
            cleared++;
            createLineParticles(i);
            grid.erase(grid.begin() + i);
            grid.insert(grid.begin(), vector<int>(WIDTH, -1));
            i++;
        }
    }
    return cleared;
}

int getShadowY(Tetromino& t) {
    if (!t.isValid()) return t.y;

    Tetromino shadow = t;
    while (canMove(shadow, 0, 1)) shadow.y++;
    return shadow.y;
}

void drawShadow(RenderWindow& window, Tetromino& t) {
    if (!t.isValid()) return;

    int shadowY = getShadowY(t);
    if (shadowY == t.y) return;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (t.shape[i][j]) {
                RectangleShape tile(Vector2f(TILE_SIZE - 4, TILE_SIZE - 4));
                tile.setPosition(300 + (t.x + j) * TILE_SIZE + 2, 50 + (shadowY + i) * TILE_SIZE + 2);
                tile.setFillColor(Color::Transparent);
                tile.setOutlineThickness(2);
                tile.setOutlineColor(Color(255, 255, 255, 120));
                window.draw(tile);
            }
        }
    }
}

void draw3DBlock(RenderWindow& window, int x, int y, Color color, bool isGhost = false) {
    float depth = 10.0f;

    if (isGhost) {
        RectangleShape face(Vector2f(TILE_SIZE - 4, TILE_SIZE - 4));
        face.setPosition(x + 2, y + 2);
        face.setFillColor(Color::Transparent);
        face.setOutlineThickness(2);
        face.setOutlineColor(Color(255, 255, 255, 120));
        window.draw(face);
        return;
    }

    ConvexShape bottomShadow;
    bottomShadow.setPointCount(4);
    bottomShadow.setPoint(0, Vector2f(x + depth, y + depth));
    bottomShadow.setPoint(1, Vector2f(x + TILE_SIZE + depth, y + depth));
    bottomShadow.setPoint(2, Vector2f(x + TILE_SIZE + depth, y + TILE_SIZE + depth));
    bottomShadow.setPoint(3, Vector2f(x + depth, y + TILE_SIZE + depth));
    bottomShadow.setFillColor(Color(0, 0, 0, 100));
    window.draw(bottomShadow);

    RectangleShape face(Vector2f(TILE_SIZE, TILE_SIZE));
    face.setPosition(x, y);
    face.setFillColor(color);
    window.draw(face);

    ConvexShape top;
    top.setPointCount(4);
    top.setPoint(0, Vector2f(x, y));
    top.setPoint(1, Vector2f(x + TILE_SIZE, y));
    top.setPoint(2, Vector2f(x + TILE_SIZE + depth, y + depth));
    top.setPoint(3, Vector2f(x + depth, y + depth));
    Color topColor(
        min(255, color.r + 120),
        min(255, color.g + 120),
        min(255, color.b + 120)
    );
    top.setFillColor(topColor);
    window.draw(top);

    ConvexShape right;
    right.setPointCount(4);
    right.setPoint(0, Vector2f(x + TILE_SIZE, y));
    right.setPoint(1, Vector2f(x + TILE_SIZE, y + TILE_SIZE));
    right.setPoint(2, Vector2f(x + TILE_SIZE + depth, y + TILE_SIZE + depth));
    right.setPoint(3, Vector2f(x + TILE_SIZE + depth, y + depth));
    Color rightColor(
        color.r * 0.35,
        color.g * 0.35,
        color.b * 0.35
    );
    right.setFillColor(rightColor);
    window.draw(right);

    ConvexShape left;
    left.setPointCount(4);
    left.setPoint(0, Vector2f(x, y));
    left.setPoint(1, Vector2f(x, y + TILE_SIZE));
    left.setPoint(2, Vector2f(x + depth, y + TILE_SIZE + depth));
    left.setPoint(3, Vector2f(x + depth, y + depth));
    Color leftColor(
        color.r * 0.55,
        color.g * 0.55,
        color.b * 0.55
    );
    left.setFillColor(leftColor);
    window.draw(left);

    ConvexShape bottom;
    bottom.setPointCount(4);
    bottom.setPoint(0, Vector2f(x, y + TILE_SIZE));
    bottom.setPoint(1, Vector2f(x + TILE_SIZE, y + TILE_SIZE));
    bottom.setPoint(2, Vector2f(x + TILE_SIZE + depth, y + TILE_SIZE + depth));
    bottom.setPoint(3, Vector2f(x + depth, y + TILE_SIZE + depth));
    Color bottomColor(
        color.r * 0.25,
        color.g * 0.25,
        color.b * 0.25
    );
    bottom.setFillColor(bottomColor);
    window.draw(bottom);

    RectangleShape innerHighlight(Vector2f(TILE_SIZE - 16, TILE_SIZE - 16));
    innerHighlight.setPosition(x + 8, y + 8);
    innerHighlight.setFillColor(Color(255, 255, 255, 100));
    window.draw(innerHighlight);

    RectangleShape specular(Vector2f(TILE_SIZE / 3, TILE_SIZE / 3));
    specular.setPosition(x + 4, y + 4);
    specular.setFillColor(Color(255, 255, 255, 150));
    window.draw(specular);

    RectangleShape outerGlow(Vector2f(TILE_SIZE + 6, TILE_SIZE + 6));
    outerGlow.setPosition(x - 3, y - 3);
    Color glowColor = color;
    glowColor.a = 60;
    outerGlow.setFillColor(Color::Transparent);
    outerGlow.setOutlineThickness(3);
    outerGlow.setOutlineColor(glowColor);
    window.draw(outerGlow);

    RectangleShape edgeHighlight(Vector2f(TILE_SIZE, TILE_SIZE));
    edgeHighlight.setPosition(x, y);
    edgeHighlight.setFillColor(Color::Transparent);
    edgeHighlight.setOutlineThickness(1);
    edgeHighlight.setOutlineColor(Color(255, 255, 255, 80));
    window.draw(edgeHighlight);
}

void drawPiecePreview(RenderWindow& window, Tetromino& t, int posX, int posY, int tileSize) {
    if (!t.isValid()) return;


    int minX = 4, maxX = -1, minY = 4, maxY = -1;     // Calculate piece bounds for centering
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (t.shape[i][j]) {
                minX = min(minX, j);
                maxX = max(maxX, j);
                minY = min(minY, i);
                maxY = max(maxY, i);
            }
        }
    }


    int pieceWidth = (maxX - minX + 1);    // Calculate piece dimensions
    int pieceHeight = (maxY - minY + 1);


    float boxWidth = 100.0f;  // Center the piece in a 4x3 grid space (box size is approximately 100x80)
    float boxHeight = 80.0f;
    float offsetX = (boxWidth - pieceWidth * tileSize) / 2.0f;
    float offsetY = (boxHeight - pieceHeight * tileSize) / 2.0f;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (t.shape[i][j]) {
                float x = posX + (j - minX) * tileSize + offsetX;
                float y = posY + (i - minY) * tileSize + offsetY;

                RectangleShape tile(Vector2f(tileSize - 2, tileSize - 2));
                tile.setPosition(x, y);
                tile.setFillColor(t.color);
                tile.setOutlineThickness(1.5);
                Color outlineColor = t.color;
                outlineColor.r = min(255, t.color.r + 80);
                outlineColor.g = min(255, t.color.g + 80);
                outlineColor.b = min(255, t.color.b + 80);
                tile.setOutlineColor(outlineColor);
                window.draw(tile);

                RectangleShape highlight(Vector2f(tileSize - 10, tileSize - 10));
                highlight.setPosition(x + 4, y + 4);
                highlight.setFillColor(Color(255, 255, 255, 80));
                window.draw(highlight);

                CircleShape corner(3);
                corner.setFillColor(Color(255, 255, 255, 120));
                corner.setPosition(x + 2, y + 2);
                window.draw(corner);
            }
        }
    }
}

void holdCurrentPiece(Tetromino& current) {
    if (!canHold || !current.isValid()) return;

    if (holdPiece.type == -1) {
        holdPiece = Tetromino(current.type);
        current = nextPiece;
        nextPiece = Tetromino(rand() % ((level == 1) ? 4 : 7));
    }
    else {
        int temp = holdPiece.type;
        holdPiece = Tetromino(current.type);
        current = Tetromino(temp);
    }
    canHold = false;
}

void drawRoundedRect(RenderWindow& window, Vector2f pos, Vector2f size, float radius, Color fill, Color border, float borderThick) {
    RectangleShape body(Vector2f(size.x - 2 * radius, size.y));
    body.setPosition(pos.x + radius, pos.y);
    body.setFillColor(fill);
    window.draw(body);

    RectangleShape bodyH(Vector2f(size.x, size.y - 2 * radius));
    bodyH.setPosition(pos.x, pos.y + radius);
    bodyH.setFillColor(fill);
    window.draw(bodyH);

    CircleShape corner(radius);
    corner.setFillColor(fill);
    corner.setPosition(pos.x, pos.y);
    window.draw(corner);
    corner.setPosition(pos.x + size.x - 2 * radius, pos.y);
    window.draw(corner);
    corner.setPosition(pos.x, pos.y + size.y - 2 * radius);
    window.draw(corner);
    corner.setPosition(pos.x + size.x - 2 * radius, pos.y + size.y - 2 * radius);
    window.draw(corner);

    if (borderThick > 0) {
        RectangleShape borderRect(Vector2f(size.x, borderThick));
        borderRect.setPosition(pos.x, pos.y);
        borderRect.setFillColor(border);
        window.draw(borderRect);
        borderRect.setPosition(pos.x, pos.y + size.y - borderThick);
        window.draw(borderRect);
        borderRect.setSize(Vector2f(borderThick, size.y));
        borderRect.setPosition(pos.x, pos.y);
        window.draw(borderRect);
        borderRect.setPosition(pos.x + size.x - borderThick, pos.y);
        window.draw(borderRect);
    }
}

void drawButton(RenderWindow& window, Vector2f pos, Vector2f size, string text, Font& font, Color bgColor, bool showNumber, int number, bool hover) {
    float radius = 10.0f;
    Vector2f buttonPos = pos;
    if (hover) buttonPos.y -= 4;

    drawRoundedRect(window, Vector2f(buttonPos.x + 4, buttonPos.y + 4), size, radius, Color(0, 0, 0, 120), Color::Transparent, 0);

    if (hover) {
        Color glowColor = bgColor;
        glowColor.a = 80;
        drawRoundedRect(window, Vector2f(buttonPos.x - 3, buttonPos.y - 3), Vector2f(size.x + 6, size.y + 6), radius + 3, glowColor, Color::Transparent, 0);
    }

    Color mainColor = bgColor;
    if (hover) {
        mainColor.r = min(255, mainColor.r + 40);
        mainColor.g = min(255, mainColor.g + 40);
        mainColor.b = min(255, mainColor.b + 40);
    }
    drawRoundedRect(window, buttonPos, size, radius, mainColor, Color(255, 255, 255, 150), 3);

    if (showNumber) {
        Text numText(to_string(number), font, 30);
        numText.setFillColor(Color(255, 255, 255));
        numText.setStyle(Text::Bold);
        FloatRect numBounds = numText.getLocalBounds();
        numText.setPosition(buttonPos.x + 25 - numBounds.width / 2, buttonPos.y + (size.y - numBounds.height) / 2 - 5);
        window.draw(numText);

        RectangleShape sep(Vector2f(2, size.y - 24));
        sep.setPosition(buttonPos.x + 60, buttonPos.y + 12);
        sep.setFillColor(Color(255, 255, 255, 100));
        window.draw(sep);


        Text buttonText(text, font, 26);   // Adjust text position when number is shown
        buttonText.setFillColor(Color(255, 255, 255));
        buttonText.setStyle(Text::Bold);
        FloatRect textBounds = buttonText.getLocalBounds();
        buttonText.setPosition(buttonPos.x + 70 + ((size.x - 70) - textBounds.width) / 2, buttonPos.y + (size.y - textBounds.height) / 2 - 5);
        window.draw(buttonText);
    }
    else {

        Text buttonText(text, font, 26);    // Center text perfectly when no number
        buttonText.setFillColor(Color(255, 255, 255));
        buttonText.setStyle(Text::Bold);
        FloatRect textBounds = buttonText.getLocalBounds();
        buttonText.setPosition(buttonPos.x + (size.x - textBounds.width) / 2, buttonPos.y + (size.y - textBounds.height) / 2 - 5);
        window.draw(buttonText);
    }
}

void drawGame(RenderWindow& window, Tetromino& current, Font& font) {
    RectangleShape bg(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    bg.setFillColor(Color(10, 10, 30));
    window.draw(bg);

    drawStars(window);
    drawBackgroundBlocks(window);
    updateAudioBars(0.016f);
    drawAudioBars(window);
    createBackgroundParticles();
    drawParticles(window);

    RectangleShape holdBox(Vector2f(140, 150));
    holdBox.setPosition(20, 50);
    holdBox.setFillColor(Color(20, 20, 50, 220));
    holdBox.setOutlineThickness(3);
    holdBox.setOutlineColor(Color(100, 120, 255, 200));
    window.draw(holdBox);

    Text holdText("HOLD", font, 18);
    holdText.setFillColor(Color(180, 200, 255));
    holdText.setStyle(Text::Bold);
    FloatRect holdBounds = holdText.getLocalBounds();
    holdText.setPosition(20 + (140 - holdBounds.width) / 2, 60);
    window.draw(holdText);
    if (holdPiece.isValid()) drawPiecePreview(window, holdPiece, 30, 95, 20);

    RectangleShape nextBox(Vector2f(140, 150));
    nextBox.setPosition(740, 50);
    nextBox.setFillColor(Color(20, 20, 50, 220));
    nextBox.setOutlineThickness(3);
    nextBox.setOutlineColor(Color(255, 120, 255, 200));
    window.draw(nextBox);

    Text nextText("NEXT", font, 18);
    nextText.setFillColor(Color(255, 180, 255));
    nextText.setStyle(Text::Bold);
    FloatRect nextBounds = nextText.getLocalBounds();
    nextText.setPosition(740 + (140 - nextBounds.width) / 2, 60);
    window.draw(nextText);
    if (nextPiece.isValid()) drawPiecePreview(window, nextPiece, 750, 95, 20);

    RectangleShape statsBox(Vector2f(140, 180));
    statsBox.setPosition(740, 220);
    statsBox.setFillColor(Color(20, 20, 50, 220));
    statsBox.setOutlineThickness(3);
    statsBox.setOutlineColor(Color(150, 100, 255, 200));
    window.draw(statsBox);

    Text stats("HP: Max", font, 22);
    stats.setFillColor(Color(200, 200, 255));
    stats.setStyle(Text::Bold);
    stats.setPosition(760, 235);
    window.draw(stats);

    Text levelText("Level: " + to_string(level), font, 20);
    levelText.setFillColor(Color(200, 200, 255));
    levelText.setPosition(760, 270);
    window.draw(levelText);

    Text scoreText("Score: " + to_string(score), font, 20);
    scoreText.setFillColor(Color(200, 200, 255));
    scoreText.setPosition(760, 300);
    window.draw(scoreText);

    Text linesText("Lines: " + to_string(linesCleared), font, 20);
    linesText.setFillColor(Color(200, 200, 255));
    linesText.setPosition(760, 330);
    window.draw(linesText);

    Text fpsText("FPS: 60", font, 16);
    fpsText.setFillColor(Color(150, 150, 200));
    fpsText.setPosition(760, 365);
    window.draw(fpsText);

    RectangleShape controlsBox(Vector2f(138, 160));
    controlsBox.setPosition(21, 420);
    controlsBox.setFillColor(Color(20, 20, 50, 230));
    controlsBox.setOutlineThickness(3);
    controlsBox.setOutlineColor(Color(100, 255, 150, 200));
    window.draw(controlsBox);

    Text controlsTitle("CONTROLS", font, 15);
    controlsTitle.setFillColor(Color(150, 255, 200));
    controlsTitle.setStyle(Text::Bold);
    FloatRect controlsTitleBounds = controlsTitle.getLocalBounds();
    controlsTitle.setPosition(90 - controlsTitleBounds.width / 2, 428);
    window.draw(controlsTitle);

    vector<string> controlLabels = { "Arrows", "Up/Spc", "C", "P" };
    vector<string> controlActions = { "Move", "Rotate", "Hold", "Pause" };

    float startY = 453;
    float lineHeight = 23;

    for (size_t i = 0; i < controlLabels.size(); i++) {
        Text label(controlLabels[i], font, 11);
        label.setFillColor(Color(150, 200, 255));
        label.setStyle(Text::Bold);
        label.setPosition(30, startY + i * lineHeight);
        window.draw(label);

        Text colon(":", font, 11);
        colon.setFillColor(Color(200, 230, 255));
        colon.setPosition(78, startY + i * lineHeight);
        window.draw(colon);

        Text action(controlActions[i], font, 11);
        action.setFillColor(Color(220, 240, 255));
        action.setPosition(88, startY + i * lineHeight);
        window.draw(action);
    }

    RectangleShape gridBg(Vector2f(WIDTH * TILE_SIZE, HEIGHT * TILE_SIZE));
    gridBg.setPosition(300, 50);
    gridBg.setFillColor(Color(5, 5, 20, 240));
    gridBg.setOutlineThickness(4);
    gridBg.setOutlineColor(Color(120, 180, 255, 180));
    window.draw(gridBg);

    for (int i = 0; i <= HEIGHT; i++) {
        RectangleShape line(Vector2f(WIDTH * TILE_SIZE, 1));
        line.setPosition(300, 50 + i * TILE_SIZE);
        line.setFillColor(Color(80, 120, 180, 50));
        window.draw(line);
    }
    for (int i = 0; i <= WIDTH; i++) {
        RectangleShape line(Vector2f(1, HEIGHT * TILE_SIZE));
        line.setPosition(300 + i * TILE_SIZE, 50);
        line.setFillColor(Color(80, 120, 180, 50));
        window.draw(line);
    }
    // FIXED: Added bounds checking when drawing grid

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            if (grid[i][j] != -1 && grid[i][j] >= 0 && grid[i][j] < 7) {
                draw3DBlock(window, 300 + j * TILE_SIZE, 50 + i * TILE_SIZE, colors[grid[i][j]]);
            }
        }
    }

    drawShadow(window, current);

    // FIXED: Check if current piece is valid before drawing
    if (current.isValid()) {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                if (current.shape[i][j]) {
                    draw3DBlock(window, 300 + (current.x + j) * TILE_SIZE, 50 + (current.y + i) * TILE_SIZE, current.color);
                }
            }
        }
    }

    window.display();
}

void drawMenu(RenderWindow& window, Font& font, GameState state, Vector2i mousePos) {
    RectangleShape bg(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    bg.setFillColor(Color(10, 10, 30));
    window.draw(bg);

    drawStars(window);
    drawBackgroundBlocks(window);
    updateAudioBars(0.016f);
    drawAudioBars(window);
    createBackgroundParticles();
    drawParticles(window);

    if (state == MENU) {
        Text logoMain("TETRIS", font, 90);
        logoMain.setFillColor(Color(100, 200, 255));
        logoMain.setStyle(Text::Bold);
        FloatRect logoMainBounds = logoMain.getLocalBounds();
        logoMain.setPosition((WINDOW_WIDTH - logoMainBounds.width) / 2, 80);

        Text logoOutline1("TETRIS", font, 90);
        logoOutline1.setFillColor(Color::Transparent);
        logoOutline1.setOutlineColor(Color(200, 100, 255, 200));
        logoOutline1.setOutlineThickness(3);
        logoOutline1.setStyle(Text::Bold);
        logoOutline1.setPosition((WINDOW_WIDTH - logoMainBounds.width) / 2, 80);
        window.draw(logoOutline1);
        window.draw(logoMain);

        Text logoEffect("EFFECT", font, 48);
        logoEffect.setFillColor(Color(200, 150, 255));
        logoEffect.setStyle(Text::Bold);
        FloatRect logoEffectBounds = logoEffect.getLocalBounds();
        logoEffect.setPosition((WINDOW_WIDTH - logoEffectBounds.width) / 2, 165);
        window.draw(logoEffect);

        for (int i = 0; i < 5; i++) {
            RectangleShape block(Vector2f(25, 25));
            block.setPosition(WINDOW_WIDTH / 2 - 75 + i * 35, 220);
            block.setFillColor(colors[i]);
            block.setOutlineThickness(2);
            block.setOutlineColor(colors[i]);
            window.draw(block);

            RectangleShape blockGlow(Vector2f(20, 20));
            blockGlow.setPosition(WINDOW_WIDTH / 2 - 72.5 + i * 35, 222.5);
            blockGlow.setFillColor(Color(255, 255, 255, 80));
            window.draw(blockGlow);
        }

        vector<string> options = { "Play Beginner", "Play Advanced", "High Scores", "Help", "Exit" };
        vector<Color> buttonColors = {
            Color(50, 120, 230),
            Color(200, 50, 230),
            Color(230, 170, 50),
            Color(50, 230, 160),
            Color(230, 50, 80)
        };

        float startY = 280;
        float buttonWidth = 400;
        float buttonHeight = 65;
        float spacing = 18;

        for (size_t i = 0; i < options.size(); i++) {
            Vector2f buttonPos((WINDOW_WIDTH - buttonWidth) / 2, startY + i * (buttonHeight + spacing));
            bool hover = mousePos.x >= buttonPos.x && mousePos.x <= buttonPos.x + buttonWidth &&
                mousePos.y >= buttonPos.y && mousePos.y <= buttonPos.y + buttonHeight;
            drawButton(window, buttonPos, Vector2f(buttonWidth, buttonHeight), options[i], font, buttonColors[i], true, i + 1, hover);
        }

        Text copyright(L"\u00A9 2025 MTY", font, 14);
        copyright.setFillColor(Color(150, 150, 200));
        FloatRect copyrightBounds = copyright.getLocalBounds();
        copyright.setPosition((WINDOW_WIDTH - copyrightBounds.width) / 2, WINDOW_HEIGHT - 20);
        window.draw(copyright);


    }
    else if (state == PAUSED) {

        RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));   // Semi-transparent overlay
        overlay.setFillColor(Color(0, 0, 0, 180));
        window.draw(overlay);


        Text pausedText("PAUSED", font, 80);    // PAUSED title
        pausedText.setFillColor(Color(100, 200, 255));
        pausedText.setStyle(Text::Bold);
        FloatRect pausedBounds = pausedText.getLocalBounds();
        pausedText.setPosition((WINDOW_WIDTH - pausedBounds.width) / 2, 150);

        Text pausedOutline("PAUSED", font, 80);
        pausedOutline.setFillColor(Color::Transparent);
        pausedOutline.setOutlineColor(Color(200, 100, 255, 200));
        pausedOutline.setOutlineThickness(3);
        pausedOutline.setStyle(Text::Bold);
        pausedOutline.setPosition((WINDOW_WIDTH - pausedBounds.width) / 2, 150);
        window.draw(pausedOutline);
        window.draw(pausedText);


        vector<string> pauseOptions = { "Continue", "Main Menu", "Exit Game" };    // Pause menu buttons
        vector<Color> pauseButtonColors = {
            Color(50, 200, 100),
            Color(100, 150, 255),
            Color(230, 50, 80)
        };

        float startY = 300;
        float buttonWidth = 350;
        float buttonHeight = 65;
        float spacing = 20;

        for (size_t i = 0; i < pauseOptions.size(); i++) {
            Vector2f buttonPos((WINDOW_WIDTH - buttonWidth) / 2, startY + i * (buttonHeight + spacing));
            bool hover = mousePos.x >= buttonPos.x && mousePos.x <= buttonPos.x + buttonWidth &&
                mousePos.y >= buttonPos.y && mousePos.y <= buttonPos.y + buttonHeight;
            drawButton(window, buttonPos, Vector2f(buttonWidth, buttonHeight), pauseOptions[i], font, pauseButtonColors[i], false, 0, hover);
        }


        Text instruction("Press P or ESC to resume", font, 18);    // Instructions
        instruction.setFillColor(Color(200, 200, 255, 200));
        FloatRect instrBounds = instruction.getLocalBounds();
        instruction.setPosition((WINDOW_WIDTH - instrBounds.width) / 2, WINDOW_HEIGHT - 80);
        window.draw(instruction);
    }
    else if (state == GAME_OVER) {

        RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));   // Semi-transparent overlay
        overlay.setFillColor(Color(0, 0, 0, 200));
        window.draw(overlay);


        float time = animationClock.getElapsedTime().asSeconds();   // Animated rotating blocks in background
        for (int i = 0; i < 8; i++) {
            float angle = time * 30 + i * 45;
            float radius = 200;
            float x = WINDOW_WIDTH / 2 + cos(angle * 3.14159 / 180) * radius;
            float y = 250 + sin(angle * 3.14159 / 180) * radius;

            RectangleShape block(Vector2f(30, 30));
            block.setPosition(x, y);
            block.setOrigin(15, 15);
            block.setRotation(angle);
            block.setFillColor(colors[i % 7]);
            block.setOutlineThickness(2);
            block.setOutlineColor(Color(255, 255, 255, 150));
            window.draw(block);
        }


        Text gameOverText("GAME OVER", font, 70);                     // GAME OVER title
        gameOverText.setFillColor(Color(255, 100, 100));
        gameOverText.setStyle(Text::Bold);
        FloatRect gameOverBounds = gameOverText.getLocalBounds();
        gameOverText.setPosition((WINDOW_WIDTH - gameOverBounds.width) / 2, 100);

        Text gameOverOutline("GAME OVER", font, 70);
        gameOverOutline.setFillColor(Color::Transparent);
        gameOverOutline.setOutlineColor(Color(255, 200, 100, 200));
        gameOverOutline.setOutlineThickness(3);
        gameOverOutline.setStyle(Text::Bold);
        gameOverOutline.setPosition((WINDOW_WIDTH - gameOverBounds.width) / 2, 100);
        window.draw(gameOverOutline);
        window.draw(gameOverText);

        // Credits section with creative design
        RectangleShape creditsBox(Vector2f(500, 280));
        creditsBox.setPosition((WINDOW_WIDTH - 500) / 2, 220);
        creditsBox.setFillColor(Color(20, 20, 50, 240));
        creditsBox.setOutlineThickness(3);
        creditsBox.setOutlineColor(Color(100, 200, 255, 200));
        window.draw(creditsBox);

        // Decorative corner accents
        for (int i = 0; i < 4; i++) {
            CircleShape corner(8);
            corner.setFillColor(colors[i]);
            if (i == 0) corner.setPosition((WINDOW_WIDTH - 500) / 2 - 4, 220 - 4);
            else if (i == 1) corner.setPosition((WINDOW_WIDTH + 500) / 2 - 4, 220 - 4);
            else if (i == 2) corner.setPosition((WINDOW_WIDTH - 500) / 2 - 4, 500 - 4);
            else corner.setPosition((WINDOW_WIDTH + 500) / 2 - 4, 500 - 4);
            window.draw(corner);
        }

        // "Created By" header
        Text createdByText("~ CREATED BY ~", font, 24);
        createdByText.setFillColor(Color(150, 200, 255));
        createdByText.setStyle(Text::Bold);
        FloatRect createdByBounds = createdByText.getLocalBounds();
        createdByText.setPosition((WINDOW_WIDTH - createdByBounds.width) / 2, 240);
        window.draw(createdByText);

        // Name 1: M. Taha Yousaf
        Text name1("M. Taha Yousaf", font, 32);
        name1.setFillColor(Color(100, 255, 200));
        name1.setStyle(Text::Bold);
        FloatRect name1Bounds = name1.getLocalBounds();
        name1.setPosition((WINDOW_WIDTH - name1Bounds.width) / 2, 290);

        Text name1Outline("M. Taha Yousaf", font, 32);
        name1Outline.setFillColor(Color::Transparent);
        name1Outline.setOutlineColor(Color(50, 200, 150, 150));
        name1Outline.setOutlineThickness(2);
        name1Outline.setStyle(Text::Bold);
        name1Outline.setPosition((WINDOW_WIDTH - name1Bounds.width) / 2, 290);
        window.draw(name1Outline);
        window.draw(name1);

        // Decorative separator
        RectangleShape sep1(Vector2f(200, 3));
        sep1.setPosition((WINDOW_WIDTH - 200) / 2, 335);
        sep1.setFillColor(Color(100, 150, 255, 150));
        window.draw(sep1);

        // Name 2: M. Ali Abbasi
        Text name2("M. Ali Abbasi", font, 32);
        name2.setFillColor(Color(255, 150, 100));
        name2.setStyle(Text::Bold);
        FloatRect name2Bounds = name2.getLocalBounds();
        name2.setPosition((WINDOW_WIDTH - name2Bounds.width) / 2, 350);

        Text name2Outline("M. Ali Abbasi", font, 32);
        name2Outline.setFillColor(Color::Transparent);
        name2Outline.setOutlineColor(Color(200, 100, 50, 150));
        name2Outline.setOutlineThickness(2);
        name2Outline.setStyle(Text::Bold);
        name2Outline.setPosition((WINDOW_WIDTH - name2Bounds.width) / 2, 350);
        window.draw(name2Outline);
        window.draw(name2);

        // Decorative separator
        RectangleShape sep2(Vector2f(200, 3));
        sep2.setPosition((WINDOW_WIDTH - 200) / 2, 395);
        sep2.setFillColor(Color(100, 150, 255, 150));
        window.draw(sep2);

        // University logo decoration
        for (int i = 0; i < 3; i++) {
            RectangleShape block(Vector2f(15, 15));
            block.setPosition((WINDOW_WIDTH - 50) / 2 + i * 20, 415);
            block.setFillColor(colors[i + 2]);
            block.setRotation(45);
            window.draw(block);
        }

        // University name
        Text uniText("Air University", font, 28);
        uniText.setFillColor(Color(200, 180, 255));
        uniText.setStyle(Text::Bold);
        FloatRect uniBounds = uniText.getLocalBounds();
        uniText.setPosition((WINDOW_WIDTH - uniBounds.width) / 2, 440);
        window.draw(uniText);

        Text locationText("Islamabad, Pakistan", font, 20);
        locationText.setFillColor(Color(150, 150, 200));
        FloatRect locationBounds = locationText.getLocalBounds();
        locationText.setPosition((WINDOW_WIDTH - locationBounds.width) / 2, 472);
        window.draw(locationText);

        // Back to menu button
        float buttonWidth = 300;
        float buttonHeight = 60;
        Vector2f buttonPos((WINDOW_WIDTH - buttonWidth) / 2, 540);
        bool hover = mousePos.x >= buttonPos.x && mousePos.x <= buttonPos.x + buttonWidth &&
            mousePos.y >= buttonPos.y && mousePos.y <= buttonPos.y + buttonHeight;
        drawButton(window, buttonPos, Vector2f(buttonWidth, buttonHeight), "Back to Menu", font, Color(80, 120, 200), false, 0, hover);

        // Final score display
        Text finalScoreText("Final Score: " + to_string(score), font, 24);
        finalScoreText.setFillColor(Color(255, 255, 100));
        finalScoreText.setStyle(Text::Bold);
        FloatRect scoreBounds = finalScoreText.getLocalBounds();
        finalScoreText.setPosition((WINDOW_WIDTH - scoreBounds.width) / 2, 620);
        window.draw(finalScoreText);
    }
    else if (state == HIGH_SCORES) {
        // Semi-transparent overlay
        RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
        overlay.setFillColor(Color(0, 0, 0, 200));
        window.draw(overlay);

        // Title
        Text titleText("HIGH SCORES", font, 70);
        titleText.setFillColor(Color(255, 200, 100));
        titleText.setStyle(Text::Bold);
        FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setPosition((WINDOW_WIDTH - titleBounds.width) / 2, 80);

        Text titleOutline("HIGH SCORES", font, 70);
        titleOutline.setFillColor(Color::Transparent);
        titleOutline.setOutlineColor(Color(200, 150, 100, 200));
        titleOutline.setOutlineThickness(3);
        titleOutline.setStyle(Text::Bold);
        titleOutline.setPosition((WINDOW_WIDTH - titleBounds.width) / 2, 80);
        window.draw(titleOutline);
        window.draw(titleText);

        // Scores box
        RectangleShape scoresBox(Vector2f(500, 400));
        scoresBox.setPosition((WINDOW_WIDTH - 500) / 2, 180);
        scoresBox.setFillColor(Color(20, 20, 50, 240));
        scoresBox.setOutlineThickness(3);
        scoresBox.setOutlineColor(Color(255, 200, 100, 200));
        window.draw(scoresBox);

        // Display top 10 scores
        for (int i = 0; i < 10; i++) {
            string rankText = to_string(i + 1) + ".";
            Text rank(rankText, font, 24);
            rank.setFillColor(Color(200, 200, 255));
            rank.setStyle(Text::Bold);
            rank.setPosition((WINDOW_WIDTH - 500) / 2 + 40, 200 + i * 35);
            window.draw(rank);

            string scoreText = to_string(highScores[i]);
            Text scoreDisplay(scoreText, font, 24);
            scoreDisplay.setFillColor(i < 3 ? colors[i] : Color(180, 180, 220));
            scoreDisplay.setStyle(i < 3 ? Text::Bold : Text::Regular);
            FloatRect scoreBounds = scoreDisplay.getLocalBounds();
            scoreDisplay.setPosition((WINDOW_WIDTH + 500) / 2 - scoreBounds.width - 40, 200 + i * 35);
            window.draw(scoreDisplay);

            // Trophy for top 3
            if (i < 3) {
                CircleShape trophy(8);
                trophy.setFillColor(colors[i]);
                trophy.setPosition((WINDOW_WIDTH - 500) / 2 + 15, 207 + i * 35);
                window.draw(trophy);
            }
        }

        // Back button
        float buttonWidth = 300;
        float buttonHeight = 60;
        Vector2f buttonPos((WINDOW_WIDTH - buttonWidth) / 2, 600);
        bool hover = mousePos.x >= buttonPos.x && mousePos.x <= buttonPos.x + buttonWidth &&
            mousePos.y >= buttonPos.y && mousePos.y <= buttonPos.y + buttonHeight;
        drawButton(window, buttonPos, Vector2f(buttonWidth, buttonHeight), "Back to Menu", font, Color(80, 120, 200), false, 0, hover);
    }
    else if (state == HELP) {
        // Semi-transparent overlay
        RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
        overlay.setFillColor(Color(0, 0, 0, 200));
        window.draw(overlay);

        // Title
        Text titleText("HELP & CONTROLS", font, 60);
        titleText.setFillColor(Color(100, 255, 200));
        titleText.setStyle(Text::Bold);
        FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setPosition((WINDOW_WIDTH - titleBounds.width) / 2, 80);

        Text titleOutline("HELP & CONTROLS", font, 60);
        titleOutline.setFillColor(Color::Transparent);
        titleOutline.setOutlineColor(Color(50, 200, 150, 200));
        titleOutline.setOutlineThickness(3);
        titleOutline.setStyle(Text::Bold);
        titleOutline.setPosition((WINDOW_WIDTH - titleBounds.width) / 2, 80);
        window.draw(titleOutline);
        window.draw(titleText);

        // Help box
        RectangleShape helpBox(Vector2f(600, 420));
        helpBox.setPosition((WINDOW_WIDTH - 600) / 2, 170);
        helpBox.setFillColor(Color(20, 20, 50, 240));
        helpBox.setOutlineThickness(3);
        helpBox.setOutlineColor(Color(100, 255, 200, 200));
        window.draw(helpBox);

        // Controls information
        vector<string> controlLabels = {
            "Arrow Left/Right:", "Arrow Down:", "Arrow Up / Space:",
            "C Key:", "P Key / ESC:", "Number Keys 1-5:"
        };
        vector<string> controlDescriptions = {
            "Move piece left/right", "Move piece down faster", "Rotate piece",
            "Hold current piece", "Pause game", "Menu shortcuts"
        };

        float startY = 200;
        for (size_t i = 0; i < controlLabels.size(); i++) {
            Text label(controlLabels[i], font, 22);
            label.setFillColor(Color(150, 220, 255));
            label.setStyle(Text::Bold);
            label.setPosition((WINDOW_WIDTH - 600) / 2 + 30, startY + i * 50);
            window.draw(label);

            Text description(controlDescriptions[i], font, 20);
            description.setFillColor(Color(200, 200, 255));
            description.setPosition((WINDOW_WIDTH - 600) / 2 + 50, startY + i * 50 + 25);
            window.draw(description);
        }

        // Scoring info
        Text scoringTitle("SCORING:", font, 24);
        scoringTitle.setFillColor(Color(255, 200, 100));
        scoringTitle.setStyle(Text::Bold);
        scoringTitle.setPosition((WINDOW_WIDTH - 600) / 2 + 30, startY + 300);
        window.draw(scoringTitle);

        vector<string> scoringInfo = {
            "1 Line = 100 pts  |  2 Lines = 300 pts",
            "3 Lines = 500 pts  |  4 Lines = 800 pts"
        };

        for (size_t i = 0; i < scoringInfo.size(); i++) {
            Text info(scoringInfo[i], font, 18);
            info.setFillColor(Color(220, 220, 255));
            info.setPosition((WINDOW_WIDTH - 600) / 2 + 50, startY + 330 + i * 25);
            window.draw(info);
        }

        // Back button
        float buttonWidth = 300;
        float buttonHeight = 60;
        Vector2f buttonPos((WINDOW_WIDTH - buttonWidth) / 2, 610);
        bool hover = mousePos.x >= buttonPos.x && mousePos.x <= buttonPos.x + buttonWidth &&
            mousePos.y >= buttonPos.y && mousePos.y <= buttonPos.y + buttonHeight;
        drawButton(window, buttonPos, Vector2f(buttonWidth, buttonHeight), "Back to Menu", font, Color(80, 200, 120), false, 0, hover);
    }
    else if (state == CREDITS) {
        // Semi-transparent overlay
        RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
        overlay.setFillColor(Color(5, 5, 15, 250));
        window.draw(overlay);

        // Animated rotating blocks in background
        float time = animationClock.getElapsedTime().asSeconds();
        for (int i = 0; i < 12; i++) {
            float angle = time * 20 + i * 30;
            float radius = 250;
            float x = WINDOW_WIDTH / 2 + cos(angle * 3.14159 / 180) * radius;
            float y = 300 + sin(angle * 3.14159 / 180) * radius;

            RectangleShape block(Vector2f(25, 25));
            block.setPosition(x, y);
            block.setOrigin(12.5, 12.5);
            block.setRotation(angle);
            Color blockColor = colors[i % 7];
            blockColor.a = 150;
            block.setFillColor(blockColor);
            block.setOutlineThickness(2);
            block.setOutlineColor(Color(255, 255, 255, 100));
            window.draw(block);
        }

        // CREDITS title
        Text creditsText("CREDITS", font, 80);
        creditsText.setFillColor(Color(100, 200, 255));
        creditsText.setStyle(Text::Bold);
        FloatRect creditsBounds = creditsText.getLocalBounds();
        creditsText.setPosition((WINDOW_WIDTH - creditsBounds.width) / 2, 80);

        Text creditsOutline("CREDITS", font, 80);
        creditsOutline.setFillColor(Color::Transparent);
        creditsOutline.setOutlineColor(Color(200, 100, 255, 200));
        creditsOutline.setOutlineThickness(3);
        creditsOutline.setStyle(Text::Bold);
        creditsOutline.setPosition((WINDOW_WIDTH - creditsBounds.width) / 2, 80);
        window.draw(creditsOutline);
        window.draw(creditsText);

        // Credits box
        RectangleShape creditsBox(Vector2f(500, 280));
        creditsBox.setPosition((WINDOW_WIDTH - 500) / 2, 200);
        creditsBox.setFillColor(Color(20, 20, 50, 240));
        creditsBox.setOutlineThickness(3);
        creditsBox.setOutlineColor(Color(100, 200, 255, 200));
        window.draw(creditsBox);

        // Decorative corner accents
        for (int i = 0; i < 4; i++) {
            CircleShape corner(8);
            corner.setFillColor(colors[i]);
            if (i == 0) corner.setPosition((WINDOW_WIDTH - 500) / 2 - 4, 200 - 4);
            else if (i == 1) corner.setPosition((WINDOW_WIDTH + 500) / 2 - 4, 200 - 4);
            else if (i == 2) corner.setPosition((WINDOW_WIDTH - 500) / 2 - 4, 480 - 4);
            else corner.setPosition((WINDOW_WIDTH + 500) / 2 - 4, 480 - 4);
            window.draw(corner);
        }

        // "Developed By" header
        Text developedByText("~ DEVELOPED BY ~", font, 24);
        developedByText.setFillColor(Color(150, 200, 255));
        developedByText.setStyle(Text::Bold);
        FloatRect developedByBounds = developedByText.getLocalBounds();
        developedByText.setPosition((WINDOW_WIDTH - developedByBounds.width) / 2, 220);
        window.draw(developedByText);

        // Name 1: Mr. Taha Yousaf
        Text name1("Mr. Taha Yousaf", font, 32);
        name1.setFillColor(Color(100, 255, 200));
        name1.setStyle(Text::Bold);
        FloatRect name1Bounds = name1.getLocalBounds();
        name1.setPosition((WINDOW_WIDTH - name1Bounds.width) / 2, 270);

        Text name1Outline("Mr. Taha Yousaf", font, 32);
        name1Outline.setFillColor(Color::Transparent);
        name1Outline.setOutlineColor(Color(50, 200, 150, 150));
        name1Outline.setOutlineThickness(2);
        name1Outline.setStyle(Text::Bold);
        name1Outline.setPosition((WINDOW_WIDTH - name1Bounds.width) / 2, 270);
        window.draw(name1Outline);
        window.draw(name1);

        // Decorative separator
        RectangleShape sep1(Vector2f(200, 3));
        sep1.setPosition((WINDOW_WIDTH - 200) / 2, 315);
        sep1.setFillColor(Color(100, 150, 255, 150));
        window.draw(sep1);

        // Name 2: Mr. Ali Abbasi
        Text name2("Mr. Ali Abbasi", font, 32);
        name2.setFillColor(Color(255, 150, 100));
        name2.setStyle(Text::Bold);
        FloatRect name2Bounds = name2.getLocalBounds();
        name2.setPosition((WINDOW_WIDTH - name2Bounds.width) / 2, 330);

        Text name2Outline("Mr. Ali Abbasi", font, 32);
        name2Outline.setFillColor(Color::Transparent);
        name2Outline.setOutlineColor(Color(200, 100, 50, 150));
        name2Outline.setOutlineThickness(2);
        name2Outline.setStyle(Text::Bold);
        name2Outline.setPosition((WINDOW_WIDTH - name2Bounds.width) / 2, 330);
        window.draw(name2Outline);
        window.draw(name2);

        // Decorative separator
        RectangleShape sep2(Vector2f(200, 3));
        sep2.setPosition((WINDOW_WIDTH - 200) / 2, 375);
        sep2.setFillColor(Color(100, 150, 255, 150));
        window.draw(sep2);

        // University logo decoration
        for (int i = 0; i < 3; i++) {
            RectangleShape block(Vector2f(15, 15));
            block.setPosition((WINDOW_WIDTH - 50) / 2 + i * 20, 395);
            block.setFillColor(colors[i + 2]);
            block.setRotation(45);
            window.draw(block);
        }

        // University name
        Text uniText("Air University", font, 28);
        uniText.setFillColor(Color(200, 180, 255));
        uniText.setStyle(Text::Bold);
        FloatRect uniBounds = uniText.getLocalBounds();
        uniText.setPosition((WINDOW_WIDTH - uniBounds.width) / 2, 420);
        window.draw(uniText);

        Text locationText("Islamabad, Pakistan", font, 20);
        locationText.setFillColor(Color(150, 150, 200));
        FloatRect locationBounds = locationText.getLocalBounds();
        locationText.setPosition((WINDOW_WIDTH - locationBounds.width) / 2, 452);
        window.draw(locationText);

        // Thank you message
        Text thankYouText("Thank you for playing!", font, 22);
        thankYouText.setFillColor(Color(255, 255, 150));
        FloatRect thankYouBounds = thankYouText.getLocalBounds();
        thankYouText.setPosition((WINDOW_WIDTH - thankYouBounds.width) / 2, 520);
        window.draw(thankYouText);

        // Exit button
        float buttonWidth = 300;
        float buttonHeight = 60;
        Vector2f buttonPos((WINDOW_WIDTH - buttonWidth) / 2, 580);
        bool hover = mousePos.x >= buttonPos.x && mousePos.x <= buttonPos.x + buttonWidth &&
            mousePos.y >= buttonPos.y && mousePos.y <= buttonPos.y + buttonHeight;
        drawButton(window, buttonPos, Vector2f(buttonWidth, buttonHeight), "Exit Game", font, Color(200, 80, 80), false, 0, hover);

        Text instruction("Press ESC or Click to Exit", font, 16);
        instruction.setFillColor(Color(200, 200, 255, 200));
        FloatRect instrBounds = instruction.getLocalBounds();
        instruction.setPosition((WINDOW_WIDTH - instrBounds.width) / 2, 660);
        window.draw(instruction);
    }

    window.display();
}

void loadHighScores() {
    ifstream file("highscores.txt");
    if (file.is_open()) {
        for (int i = 0; i < 10; i++) {
            if (!(file >> highScores[i])) highScores[i] = 0;
        }
        file.close();
    }
    sort(highScores.rbegin(), highScores.rend());
}

void saveHighScores() {
    if (score > highScores[9]) {
        highScores[9] = score;
        sort(highScores.rbegin(), highScores.rend());
        ofstream file("highscores.txt");
        if (file.is_open()) {
            for (int i = 0; i < 10; i++) file << highScores[i] << "\n";
            file.close();
        }
    }
}

int main() {
    srand(time(0));

    ContextSettings settings;
    settings.antialiasingLevel = 8;

    RenderWindow window(VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "TETRIS EFFECT", Style::Close, settings);
    window.setFramerateLimit(60);
    window.setVerticalSyncEnabled(true);

    Font font;
    const char* fontPath = "assets/font.ttf";
    if (!ifstream(fontPath).good()) {
#ifdef _WIN32
        fontPath = "C:/Windows/Fonts/arial.ttf";
#else
        fontPath = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
#endif
    }
    if (!font.loadFromFile(fontPath)) {
        cerr << "Place a TrueType font at assets/font.ttf and restart.\n";
        return 1;
    }

    // Optional local soundtrack. A fresh clone can run silently.
    const char* musicPath = "assets/music.mp3";
    if (ifstream(musicPath).good() && backgroundMusic.openFromFile(musicPath)) {
        backgroundMusic.setLoop(true);
        backgroundMusic.setVolume(50);
        backgroundMusic.play();
    }

    initializeStars();
    initializeAudioBars();
    initializeBackgroundBlocks();
    loadHighScores();

    GameState gameState = MENU;
    Tetromino current(-1);
    Clock clock, moveClock;
    float timer = 0;
    float delay = 0.5;
    float moveDelay = 0.15;
    bool rotatePressed = false;

    while (window.isOpen()) {
        Vector2i mousePos = Mouse::getPosition(window);

        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) window.close();

            if (event.type == Event::MouseButtonPressed && event.mouseButton.button == Mouse::Left) {
                if (gameState == MENU) {
                    vector<float> buttonYPositions = { 280, 363, 446, 529, 612 };
                    float buttonWidth = 400;
                    float buttonHeight = 65;
                    float buttonX = (WINDOW_WIDTH - buttonWidth) / 2;

                    for (int i = 0; i < 5; i++) {
                        if (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonWidth &&
                            mousePos.y >= buttonYPositions[i] && mousePos.y <= buttonYPositions[i] + buttonHeight) {
                            if (i == 0) {
                                level = 1; score = 0; linesCleared = 0;
                                grid = vector<vector<int>>(HEIGHT, vector<int>(WIDTH, -1));
                                int startPiece = rand() % 4;
                                current = Tetromino(startPiece);
                                nextPiece = Tetromino(rand() % 4);
                                holdPiece = Tetromino(-1);
                                canHold = true;
                                gameState = PLAYING;
                                delay = 0.5;
                                particles.clear();
                            }
                            else if (i == 1) {
                                level = 2; score = 0; linesCleared = 0;
                                grid = vector<vector<int>>(HEIGHT, vector<int>(WIDTH, -1));
                                int startPiece = rand() % 7;
                                current = Tetromino(startPiece);
                                nextPiece = Tetromino(rand() % 7);
                                holdPiece = Tetromino(-1);
                                canHold = true;
                                gameState = PLAYING;
                                delay = 0.3;
                                particles.clear();
                            }
                            else if (i == 2) { // High Scores
                                gameState = HIGH_SCORES;
                            }
                            else if (i == 3) { // Help
                                gameState = HELP;
                            }
                            else if (i == 4) { // Exit - show credits first
                                gameState = CREDITS;
                            }
                            break;
                        }
                    }
                }
                else if (gameState == PAUSED) {
                    // Pause menu button handling
                    vector<float> buttonYPositions = { 300, 385, 470 };
                    float buttonWidth = 350;
                    float buttonHeight = 65;
                    float buttonX = (WINDOW_WIDTH - buttonWidth) / 2;

                    for (int i = 0; i < 3; i++) {
                        if (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonWidth &&
                            mousePos.y >= buttonYPositions[i] && mousePos.y <= buttonYPositions[i] + buttonHeight) {
                            if (i == 0) { // Continue
                                gameState = PLAYING;
                                clock.restart();
                            }
                            else if (i == 1) { // Main Menu
                                gameState = MENU;
                                particles.clear();
                            }
                            else if (i == 2) { // Exit Game
                                window.close();
                            }
                            break;
                        }
                    }
                }
                else if (gameState == GAME_OVER) {
                    // Back to Menu button handling
                    float buttonWidth = 300;
                    float buttonHeight = 60;
                    float buttonX = (WINDOW_WIDTH - buttonWidth) / 2;
                    float buttonY = 540;

                    if (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonWidth &&
                        mousePos.y >= buttonY && mousePos.y <= buttonY + buttonHeight) {
                        gameState = MENU;
                        particles.clear();
                    }
                }
                else if (gameState == HIGH_SCORES || gameState == HELP) {
                    // Back button handling
                    float buttonWidth = 300;
                    float buttonHeight = 60;
                    float buttonX = (WINDOW_WIDTH - buttonWidth) / 2;
                    float buttonY = (gameState == HIGH_SCORES) ? 600 : 610;

                    if (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonWidth &&
                        mousePos.y >= buttonY && mousePos.y <= buttonY + buttonHeight) {
                        gameState = MENU;
                        particles.clear();
                    }
                }
                else if (gameState == CREDITS) {
                    // Exit button handling
                    float buttonWidth = 300;
                    float buttonHeight = 60;
                    float buttonX = (WINDOW_WIDTH - buttonWidth) / 2;
                    float buttonY = 580;

                    if (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonWidth &&
                        mousePos.y >= buttonY && mousePos.y <= buttonY + buttonHeight) {
                        window.close();
                    }
                }
            }

            if (event.type == Event::KeyPressed) {
                if (gameState == MENU) {
                    // Keyboard shortcuts for main menu
                    if (event.key.code == Keyboard::Num1) {
                        // Play Beginner
                        level = 1; score = 0; linesCleared = 0;
                        grid = vector<vector<int>>(HEIGHT, vector<int>(WIDTH, -1));
                        int startPiece = rand() % 4;
                        current = Tetromino(startPiece);
                        nextPiece = Tetromino(rand() % 4);
                        holdPiece = Tetromino(-1);
                        canHold = true;
                        gameState = PLAYING;
                        delay = 0.5;
                        particles.clear();
                    }
                    else if (event.key.code == Keyboard::Num2) {
                        // Play Advanced
                        level = 2; score = 0; linesCleared = 0;
                        grid = vector<vector<int>>(HEIGHT, vector<int>(WIDTH, -1));
                        int startPiece = rand() % 7;
                        current = Tetromino(startPiece);
                        nextPiece = Tetromino(rand() % 7);
                        holdPiece = Tetromino(-1);
                        canHold = true;
                        gameState = PLAYING;
                        delay = 0.3;
                        particles.clear();
                    }
                    else if (event.key.code == Keyboard::Num3) {

                        gameState = HIGH_SCORES;    // High Scores
                    }
                    else if (event.key.code == Keyboard::Num4) {
                        // Help
                        gameState = HELP;
                    }
                    else if (event.key.code == Keyboard::Num5 || event.key.code == Keyboard::Escape) {

                        gameState = CREDITS;  // Show credits before exit
                    }
                }
                else if (gameState == PLAYING) {
                    if (event.key.code == Keyboard::P || event.key.code == Keyboard::Escape) {
                        gameState = PAUSED;
                    }
                    else if (event.key.code == Keyboard::C) {
                        holdCurrentPiece(current);
                    }
                }
                else if (gameState == PAUSED) {
                    if (event.key.code == Keyboard::P || event.key.code == Keyboard::Escape) {
                        gameState = PLAYING;
                        clock.restart();
                    }
                    else if (event.key.code == Keyboard::Num1 || event.key.code == Keyboard::C) {

                        gameState = PLAYING;   // Continue (hotkey)
                        clock.restart();
                    }
                    else if (event.key.code == Keyboard::Num2 || event.key.code == Keyboard::M) {

                        gameState = MENU;   // Main Menu (hotkey)
                        particles.clear();
                    }
                    else if (event.key.code == Keyboard::Num3 || event.key.code == Keyboard::Q) {

                        window.close();  // Exit (hotkey)
                    }
                }
                else if (gameState == GAME_OVER) {
                    if (event.key.code == Keyboard::Enter || event.key.code == Keyboard::Space || event.key.code == Keyboard::Escape) {
                        gameState = MENU;
                        particles.clear();
                    }
                }
                else if (gameState == HIGH_SCORES || gameState == HELP) {
                    if (event.key.code == Keyboard::Enter || event.key.code == Keyboard::Space || event.key.code == Keyboard::Escape) {
                        gameState = MENU;
                        particles.clear();
                    }
                }
                else if (gameState == CREDITS) {
                    if (event.key.code == Keyboard::Escape || event.key.code == Keyboard::Enter) {
                        window.close();
                    }
                }
            }
        }

        if (gameState == PLAYING) {

            if (!current.isValid()) {               // FIXED: Safety check for current piece
                int maxShape = (level == 1) ? 4 : 7;
                current = Tetromino(rand() % maxShape);
            }

            float time = clock.restart().asSeconds();
            timer += time;
            updateParticles(time);
            updateStars(time);
            updateBackgroundBlocks(time);
            float moveTime = moveClock.getElapsedTime().asSeconds();

            Tetromino temp = current;

            if (moveTime > moveDelay) {
                if (Keyboard::isKeyPressed(Keyboard::Left)) {
                    temp.x--;
                    if (canMove(temp, 0, 0)) current = temp;
                    moveClock.restart();
                }
                if (Keyboard::isKeyPressed(Keyboard::Right)) {
                    temp.x++;
                    if (canMove(temp, 0, 0)) current = temp;
                    moveClock.restart();
                }
                if (Keyboard::isKeyPressed(Keyboard::Down)) {
                    temp.y++;
                    if (canMove(temp, 0, 0)) {
                        current = temp;
                        score += 1;
                    }
                    moveClock.restart();
                }
            }

            if (Keyboard::isKeyPressed(Keyboard::Up) || Keyboard::isKeyPressed(Keyboard::Space)) {
                if (!rotatePressed) {
                    rotate(current);
                    rotatePressed = true;
                }
            }
            else {
                rotatePressed = false;
            }

            if (timer > delay) {
                timer = 0;
                temp = current;
                temp.y++;
                if (canMove(temp, 0, 0)) {
                    current = temp;
                }
                else {
                    place(current);
                    int cleared = clearRows();

                    if (cleared > 0) {
                        linesCleared += cleared;
                        int points[] = { 0, 100, 300, 500, 800 };
                        score += points[cleared] * level;
                    }

                    current = nextPiece;
                    int maxShape = (level == 1) ? 4 : 7;
                    // FIXED: Ensure next piece is always valid
                    nextPiece = Tetromino(rand() % maxShape);
                    canHold = true;

                    if (!canMove(current, 0, 0)) {
                        saveHighScores();
                        gameState = GAME_OVER;
                    }
                }
            }

            drawGame(window, current, font);
        }
        else {
            float time = clock.restart().asSeconds();
            updateParticles(time);
            updateStars(time);
            updateBackgroundBlocks(time);
            drawMenu(window, font, gameState, mousePos);
        }
    }

    return 0; // End of the Game TETRIS
}
