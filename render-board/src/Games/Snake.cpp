#include "Snake.h"
#include "UARTReceiver.h"

CRGBPalette16 Snake::snakePalette;

// Static Memory Allocations
#define sx ((int8_t*)SharedAppMemory)
#define sy ((int8_t*)(SharedAppMemory + 256))
#define sz ((int8_t*)(SharedAppMemory + 512))
int Snake::snakeLen = 0;

// Everything is a 2x2x2 block (owner, 2026-12-20): the game runs on a grid
// half the size of the canvas in each direction.
static constexpr int GX = RNDR_X / 2, GY = RNDR_Y / 2, GZ = RNDR_Z / 2;
static void block(int x, int y, int z, const CRGB &c) {
    for (int i = 0; i < 8; ++i) setVoxel(x * 2 + (i & 1), y * 2 + (i >> 1 & 1), z * 2 + (i >> 2), c);
}

int8_t Snake::dx = 0; int8_t Snake::dy = 0; int8_t Snake::dz = 0;
int8_t Snake::pDx = 0; int8_t Snake::pDy = 0; int8_t Snake::pDz = 0;
int8_t Snake::ax = 0; int8_t Snake::ay = 0; int8_t Snake::az = 0;
unsigned long Snake::lastMoveTime = 0;
unsigned long Snake::moveInterval = 250;

void Snake::spawnApple() {
    bool valid = false;
    while (!valid) {
        ax = random(0, GX);
        ay = random(0, GY);
        az = random(0, GZ);
        valid = true;
        // Ensure the apple doesn't spawn inside the snake's body
        for (int i = 0; i < snakeLen; i++) {
            if (sx[i] == ax && sy[i] == ay && sz[i] == az) {
                valid = false;
                break;
            }
        }
    }
}

void Snake::resetGame() {
    snakeLen = 3;
    sx[0] = GX / 2; sy[0] = GY / 2; sz[0] = GZ / 2;
    sx[1] = sx[0] - 1;  sy[1] = sy[0];      sz[1] = sz[0];
    sx[2] = sx[0] - 2;  sy[2] = sy[0];      sz[2] = sz[0];
    
    dx = 1; dy = 0; dz = 0;
    pDx = 1; pDy = 0; pDz = 0;
    
    moveInterval = 300; // Start at a comfortable speed
    spawnApple();

    // WILD MOUSE RANDOM PALETTE INJECTION
    // 50/50 chance of a solid vibrant color vs a flowing organic gradient
    if (random8(2) == 0) {
        snakePalette = CRGBPalette16(PaletteUtils::getRandomVibrantColor());
    } else {
        snakePalette = PaletteUtils::getRandomClassicOrganicPalette();
    }
}

void Snake::playGameOver() {
    // Flash Red
    for (int i = 0; i < 3; i++) {
        clearAll();
        for (int j = 0; j < snakeLen; j++) {
            block(sx[j], sy[j], sz[j], CRGB::Red);
        }
        showCube();
        delay(200);
        clearAll();
        showCube();
        delay(200);
    }
    resetGame();
}

void Snake::handleInput(GamepadState pad) {
    if (!pad.connected) return;

    bool upPressed    = pad.dpad & CubinaInput::DpadUp    || pad.axisY < -200;
    bool downPressed  = pad.dpad & CubinaInput::DpadDown  || pad.axisY > 200;
    bool leftPressed  = pad.dpad & CubinaInput::DpadLeft  || pad.axisX < -200;
    bool rightPressed = pad.dpad & CubinaInput::DpadRight || pad.axisX > 200;

#ifdef HARDWARE_BURNCUBE
    // 90-degree CW hardware rotation map
    bool tempUp = upPressed;
    upPressed = leftPressed;
    leftPressed = downPressed;
    downPressed = rightPressed;
    rightPressed = tempUp;
#endif

    // X / Y Axis Navigation (D-Pad or Left Stick)
    if (upPressed) {
        if (dy == 0) { pDx = 0; pDy = 1; pDz = 0; }
    } else if (downPressed) {
        if (dy == 0) { pDx = 0; pDy = -1; pDz = 0; }
    } else if (leftPressed) {
        if (dx == 0) { pDx = 1; pDy = 0; pDz = 0; } // FLIPPED X POLARITY
    } else if (rightPressed) {
        if (dx == 0) { pDx = -1; pDy = 0; pDz = 0; } // FLIPPED X POLARITY
    }
    
    // Z Axis Navigation (Y/X to raise, B/A to lower)
    if (pad.x || pad.y) {
        if (dz == 0) { pDx = 0; pDy = 0; pDz = 1; }
    } else if (pad.a || pad.b) {
        if (dz == 0) { pDx = 0; pDy = 0; pDz = -1; }
    }
}
void Snake::updatePhysics() {
    // Lock in the buffered direction
    dx = pDx; dy = pDy; dz = pDz;

    int8_t nx = sx[0] + dx;
    int8_t ny = sy[0] + dy;
    int8_t nz = sz[0] + dz;

    // --- SEAMLESS WRAPPING (Toroidal Space) ---
    if (nx < 0) nx = GX - 1;
    else if (nx >= GX) nx = 0;
    
    if (ny < 0) ny = GY - 1;
    else if (ny >= GY) ny = 0;
    
    if (nz < 0) nz = GZ - 1;
    else if (nz >= GZ) nz = 0;

    // Self Collision (The only way to die)
    for (int i = 0; i < snakeLen; i++) {
        if (sx[i] == nx && sy[i] == ny && sz[i] == nz) {
            playGameOver();
            return;
        }
    }

    // Shift body
    for (int i = snakeLen - 1; i > 0; i--) {
        sx[i] = sx[i - 1];
        sy[i] = sy[i - 1];
        sz[i] = sz[i - 1];
    }
    
    // Update head
    sx[0] = nx;
    sy[0] = ny;
    sz[0] = nz;

    // Check Apple
    if (nx == ax && ny == ay && nz == az) {
        if (snakeLen < MAX_LEN) snakeLen++;
        spawnApple();
        // Speed up slightly as you grow, cap at very fast
        if (moveInterval > 100) moveInterval -= 5; 
    }
}

void Snake::drawFrame() {
    clearAll();

    // Draw the Apple (Slow glowing rainbow single pixel)
    uint8_t hue = (millis() / 20) % 256; 
    block(ax, ay, az, CHSV(hue, 255, 255));

    // Draw the Snake
    for (int i = 0; i < snakeLen; i++) {
        if (i == 0) {
            block(sx[i], sy[i], sz[i], CRGB::White); // Head
        } else {
            // Map the body segment along the chosen palette
            uint8_t colorIndex = (i * 255) / snakeLen;
            CRGB bodyColor = ColorFromPalette(snakePalette, colorIndex, 255, LINEARBLEND);
            
            // Subtly fade brightness towards the tail
            uint8_t brightness = map(i, 0, snakeLen, 255, 50);
            bodyColor.nscale8(brightness);
            
            block(sx[i], sy[i], sz[i], bodyColor);
        }
    }
}

void Snake::run() {
    Serial.println("Starting 3D Volumetric Snake...");
    resetGame();
    lastMoveTime = millis();
    uint32_t lastFrame = 0;
    
    while (true) {
        if (millis() - lastFrame >= 16) {
            GamepadState p1 = RemoteInputs::gamepad (ROLE_MASTER);
            GamepadState p2 = RemoteInputs::gamepad (ROLE_PLAYER_2);
            GamepadState activePad = p1.connected ? p1 : p2; 
            
            if (activePad.connected && activePad.miscButtons) {
                break; // Exit to menu
            }

            handleInput(activePad);

            if (millis() - lastMoveTime >= moveInterval) {
                updatePhysics();
                lastMoveTime = millis();
            }

            drawFrame();
            showCube(); 
            lastFrame = millis();
        }
    }
}

void Snake::renderIcon(TextureState& tex) {
    // A snake that runs along the glass, climbs and dives into the volume.
    const int NUM_PTS = 13;
    static const int8_t pts[NUM_PTS][3] = {
        {0,0,2}, {0,1,2}, {0,2,2}, {0,3,2}, {0,3,3}, {0,3,4}, {0,3,5},
        {1,3,5}, {2,3,5}, {3,3,5}, {3,2,5}, {3,1,5}, {3,1,4}};
    for (int i = 0; i < NUM_PTS; i++) {
        CRGB col = CRGB::White;  // the head is last
        if (i < NUM_PTS - 1) {
            col = CHSV((i * 255) / NUM_PTS, 255, 255);
            col.nscale8(map(i, 0, NUM_PTS, 60, 255));
        }
        block(pts[i][0], pts[i][1], pts[i][2], col);
    }
    block(3, 1, 2, CHSV((millis() / 20) % 256, 255, 255));  // the apple, in its path
}
