#include "Breakout.h"
#include "GameSound.h"
#include "UARTReceiver.h"
#if CUBINA_WEB_REMOTE
#include "WebRemote.h"
#endif

// --- STATIC ALLOCATIONS ---
BreakoutMode Breakout::currentMode = MODE_CLASSIC;


// A pointer to a 2D array allows you to keep using bricks[x][y][z] normally!
#define bricks ((bool (*)[RNDR_Y][RNDR_Z])SharedAppMemory)
#define explosions ((Breakout::Explosion*)(SharedAppMemory + 4096))

int Breakout::bricksRemaining = 0;
bool Breakout::ballInPlay = false;

float Breakout::paddleX = (RNDR_X - Breakout::PADDLE) / 2.0f;
float Breakout::paddleY = (RNDR_Y - Breakout::PADDLE) / 2.0f;

float Breakout::ballX = 0.0f;
float Breakout::ballY = 0.0f;
float Breakout::ballZ = 0.0f;
float Breakout::velX = 0.0f;
float Breakout::velY = 0.0f;
float Breakout::velZ = 0.0f;

uint8_t Breakout::explosionCount = 0;

const CRGB BRICK_COLORS[4] = {
    CRGB::Blue,        // Z = 12 (Bottom layer)
    CRGB::Green,       // Z = 13
    CRGB::Yellow,      // Z = 14
    CRGB::Red          // Z = 15 (Top layer)
};

// =========================================================================
//                          THE SUBMENU
// =========================================================================
bool Breakout::runSubMenu() {
    int menuIndex = 0;
    const int TOTAL_MODES = 3;
    uint32_t lastInputTime = millis();

    while (true) {
        GamepadState p1 = RemoteInputs::gamepad (ROLE_MASTER);
        GamepadState p2 = RemoteInputs::gamepad (ROLE_PLAYER_2);
        GamepadState activePad = p1.connected ? p1 : p2;

        if (activePad.connected && millis() - lastInputTime > 200) {
            
            if (activePad.dpad & (CubinaInput::DpadRight | CubinaInput::DpadDown) || activePad.axisX > 200 || activePad.axisY > 200) {
                menuIndex = (menuIndex + 1) % TOTAL_MODES;
                lastInputTime = millis();
            } else if (activePad.dpad & (CubinaInput::DpadLeft | CubinaInput::DpadUp) || activePad.axisX < -200 || activePad.axisY < -200) {
                menuIndex = (menuIndex - 1 + TOTAL_MODES) % TOTAL_MODES;
                lastInputTime = millis();
            }

            // A and B take the shown mode; X is Zoom thru and Y is Watch, so
            // the tablet can pick without the arrows (owner, 2026-12-20).
            if (activePad.a || activePad.b || activePad.x || activePad.y) {
                currentMode = activePad.x ? MODE_OVERDRIVE : activePad.y ? MODE_WATCH
                                          : static_cast<BreakoutMode>(menuIndex);
                Serial.printf("[Breakout] mode %s\n", currentMode == MODE_CLASSIC ? "Classic"
                              : currentMode == MODE_OVERDRIVE ? "Zoom thru" : "Watch");
                return true; 
            }
            if (activePad.miscButtons) return false; 
        }

        clearAll();
        
        // Previews fill the whole cube, like the game itself.
        const int midX = RNDR_X / 2, midY = RNDR_Y / 2;
        for(int px = 0; px < PADDLE; px++) {
            for(int py = 0; py < PADDLE; py++) {
                setVoxel(midX - PADDLE / 2 + px, midY - PADDLE / 2 + py, 0, CRGB::Green);
            }
        }

       auto drawSubBall = [&](int bx, int by, int bz, CRGB col) {
            for(int dx=0; dx<2; dx++) for(int dy=0; dy<2; dy++) for(int dz=0; dz<2; dz++) setVoxel(bx+dx, by+dy, bz+dz, col);
        };

        if (menuIndex == 0) { 
            // --- CLASSIC MODE DIORAMA ---
            for (int z = 12; z <= 15; z++) {
                CRGB col = BRICK_COLORS[z - 12];
                for (int x = 0; x < RNDR_X; x++) {
                    for (int y = 0; y < RNDR_Y; y++) {
                        setVoxel(x, y, z, col);
                    }
                }
            }
            drawSubBall(midX - 1, midY - 1, 5, CRGB::White); 
        } 
        else { 
            // --- BREAKTHRU (OVERDRIVE) DIORAMA (Watch: the ball low, on the paddle) ---
            for (int z = 12; z <= 15; z++) {
                CRGB col = BRICK_COLORS[z - 12];
                for (int x = 0; x < RNDR_X; x++) {
                    for (int y = 0; y < RNDR_Y; y++) {
                        // Thresholds are for an 8-wide hole pattern.
                        const float sx = 8.0f / RNDR_X, sy = 8.0f / RNDR_Y;
                        const float ox = (x - (RNDR_X - 1) / 2.0f) * sx, oy = (y - (RNDR_Y - 1) / 2.0f) * sy;
                        float dSq = ox * ox + oy * oy;
                        float threshold = 0.0f;
                        if (z == 12) threshold = 8.0f; 
                        else if (z == 13) threshold = 5.0f; 
                        else if (z == 14) threshold = 2.0f;
                        else if (z == 15) threshold = 0.5f;
                        float noise = ((x * 23 ^ y * 17 ^ z * 7) % 10) / 10.0f; 
                        if (dSq > threshold + (noise * 4.0f)) {
                            setVoxel(x, y, z, col);
                        }
                    }
                }
            }
            // Ball on its way through the hole, with a fading trail.
            if (menuIndex == 2) {
                drawSubBall(midX - 1, midY - 1, 1, CRGB::White);
            } else {
                drawSubBall(midX - 1, midY - 1, 9, CRGB::White);
                drawSubBall(midX - 1, midY - 1, 6, CRGB(90, 90, 90));
                drawSubBall(midX - 1, midY - 1, 3, CRGB(30, 30, 30));
            }
        }
        showCube(); 
        delay(15);
    }
}

// =========================================================================
//                          GAME ENGINE
// =========================================================================
void Breakout::resetLevel() {
    bricksRemaining = 0;
    explosionCount = 0;

    for(int x=0; x<RNDR_X; x++) {
        for(int y=0; y<RNDR_Y; y++) {
            for(int z=0; z<RNDR_Z; z++) {
                bricks[x][y][z] = false;
            }
        }
    }
    
    for(int z = 12; z <= 15; z++) {
        for(int x = 0; x < RNDR_X; x++) {
            for(int y = 0; y < RNDR_Y; y++) {
                bricks[x][y][z] = true;
                bricksRemaining++;
            }
        }
    }
    resetBall();
}

void Breakout::resetBall() {
    ballInPlay = false;
    ballX = paddleX + PADDLE / 2.0f - 1.0f; // Centers the 2x2 ball over the paddle
    ballY = paddleY + PADDLE / 2.0f - 1.0f;
    ballZ = 1.0f; // Rests exactly on top of the 1-high paddle (Z=0)
    velX = 0.0f;
    velY = 0.0f;
    velZ = 0.0f;
}

void Breakout::handleInput(GamepadState pad) {
    if (!pad.connected) return;

    float moveSpeed = 0.4f;
    float ax = -(pad.axisX / 512.0f);
    float ay = -(pad.axisY / 512.0f);

#ifdef HARDWARE_BURNCUBE
    // Apply a 90-degree clockwise rotation to the joystick floats
    float tempAx = ax;
    ax = -ay;
    ay = tempAx;
#endif

    if (abs(ax) > 0.2f) paddleX += ax * moveSpeed;
    if (abs(ay) > 0.2f) paddleY += ay * moveSpeed;

#if CUBINA_WEB_REMOTE
    // The tablet: the paddle goes as far as the finger did (owner, 2026-12-20).
    float nx, ny;
    if (WebRemote::takeNudge(nx, ny)) {
        float mx = -nx, my = -ny;
#ifdef HARDWARE_BURNCUBE
        const float t = mx;
        mx = -my;
        my = t;
#endif
        paddleX += mx;
        paddleY += my;
        // Overdrive steers the ball with the same motion.
        ax = constrain(mx * 3.0f, -1.0f, 1.0f);
        ay = constrain(my * 3.0f, -1.0f, 1.0f);
    }
#endif

    if (paddleX < 0.0f) paddleX = 0.0f;
    if (paddleX > RNDR_X - PADDLE) paddleX = RNDR_X - PADDLE;
    if (paddleY < 0.0f) paddleY = 0.0f;
    if (paddleY > RNDR_Y - PADDLE) paddleY = RNDR_Y - PADDLE;

    if (ballInPlay && currentMode == MODE_OVERDRIVE) {
        if (velZ > 0.0f) {
            if (abs(ax) > 0.2f) velX += ax * 0.08f;
            if (abs(ay) > 0.2f) velY += ay * 0.08f;
            
            if (velX > 0.4f) velX = 0.4f; if (velX < -0.4f) velX = -0.4f;
            if (velY > 0.4f) velY = 0.4f; if (velY < -0.4f) velY = -0.4f;
        } 
    }

    bool launchPressed = pad.a || pad.b || pad.x || pad.y;
    if (!ballInPlay && launchPressed) {
        ballInPlay = true;
        if (currentMode == MODE_OVERDRIVE) {
            velZ = 0.26f; 
            velX = 0.0f; 
            velY = 0.0f;
        } else {
            velZ = 0.20f; 
            velX = (random(0, 100) / 1000.0f) - 0.05f; 
            velY = (random(0, 100) / 1000.0f) - 0.05f;
        }
    }
}

void Breakout::updatePhysics() {
    if (!ballInPlay) {
        ballX = paddleX + PADDLE / 2.0f - 1.0f;
        ballY = paddleY + PADDLE / 2.0f - 1.0f;
        return;
    }

    int prevX = (int)ballX;
    int prevY = (int)ballY;
    int prevZ = (int)ballZ;

    ballX += velX;
    ballY += velY;
    ballZ += velZ;

    // --- WALL COLLISIONS ---
    bool hitX = false, hitY = false, hitZ = false;

    if (ballX < 0.0f) { ballX = 0.0f; velX = -velX; hitX = true; }
    if (ballX >= RNDR_X - 2.0f) { ballX = RNDR_X - 2.0f; velX = -velX; hitX = true; }
    
    if (ballY < 0.0f) { ballY = 0.0f; velY = -velY; hitY = true; }
    if (ballY >= RNDR_Y - 2.0f) { ballY = RNDR_Y - 2.0f; velY = -velY; hitY = true; }
    
    if (ballZ >= RNDR_Z - 2.0f) { ballZ = RNDR_Z - 2.0f; velZ = -velZ; hitZ = true; }

    // THE FIX: Corner Trap Ejector
    // If steered into a top corner, blast it out with randomized horizontal momentum
    if (hitZ && (hitX || hitY)) {
        float randX = random(15, 35) / 100.0f;
        float randY = random(15, 35) / 100.0f;

        if (ballX <= 0.0f) velX = randX;
        else if (ballX >= RNDR_X - 2.0f) velX = -randX;
        else velX = (random(0, 2) == 0 ? randX : -randX);

        if (ballY <= 0.0f) velY = randY;
        else if (ballY >= RNDR_Y - 2.0f) velY = -randY;
        else velY = (random(0, 2) == 0 ? randY : -randY);
    }

   // --- PADDLE COLLISION (Paddle is at Z = 0) ---
    if (ballZ < 1.0f && velZ < 0.0f) {
        // THE FIX: Tightened the hitbox so the ball must visibly overlap the paddle.
        // No more magical edge-case bounces when the paddle "really isn't there".
        if (ballX + 1.5f >= paddleX && ballX + 0.5f <= paddleX + PADDLE &&
            ballY + 1.5f >= paddleY && ballY + 0.5f <= paddleY + PADDLE) {
            
            ballZ = 1.0f;
            velZ = -velZ; 
            GameSound::play(GameSound::BreakoutPaddle);

            // THE FIX: Apply hit-offset momentum AND randomness to BOTH modes!
            float hitOffsetX = (ballX + 1.0f) - (paddleX + PADDLE / 2.0f); 
            float hitOffsetY = (ballY + 1.0f) - (paddleY + PADDLE / 2.0f); 
            
            velX += hitOffsetX * 0.08f + ((random(0, 100) / 1000.0f) - 0.05f);
            velY += hitOffsetY * 0.08f + ((random(0, 100) / 1000.0f) - 0.05f);

            if (velX > 0.3f) velX = 0.3f; if (velX < -0.3f) velX = -0.3f;
            if (velY > 0.3f) velY = 0.3f; if (velY < -0.3f) velY = -0.3f;
        } 
    }
    
    // THE FIX: Instant Death. If it slips past the paddle, 
    // immediately kill the ball so it doesn't linger or magically bounce.
    if (ballZ < 0.2f) {
        GameSound::play(GameSound::BreakoutLost);
        resetBall();
        return;
    }

    // --- BRICK COLLISIONS ---
    bool hitBrick = false;
    for(int dx=0; dx<2; dx++) {
        for(int dy=0; dy<2; dy++) {
            for(int dz=0; dz<2; dz++) {
                int currX = (int)ballX + dx;
                int currY = (int)ballY + dy;
                int currZ = (int)ballZ + dz;

                if (currX >= 0 && currX < RNDR_X && currY >= 0 && currY < RNDR_Y && currZ >= 12 && currZ < RNDR_Z) {
                    if (bricks[currX][currY][currZ]) {
                        bricks[currX][currY][currZ] = false; 
                        bricksRemaining--;
                        hitBrick = true;

                        if (explosionCount < 64) {
                            explosions[explosionCount++] = {(int8_t)currX, (int8_t)currY, (int8_t)currZ, (uint32_t)millis()};
                        }
                    }
                }
            }
        }
    }

    if (hitBrick) {
        GameSound::play(GameSound::BreakoutBrick);
        if (currentMode == MODE_CLASSIC) {
            if ((int)ballZ != prevZ) velZ = -velZ; 
            else if ((int)ballX != prevX) velX = -velX; 
            else if ((int)ballY != prevY) velY = -velY; 
            else velZ = -velZ;
        } else {
            // THE FIX: Breakthru Turbulence!
            // Smashing through a brick imparts a chaotic wobble to the flight path
            velX += ((random(0, 100) / 1000.0f) - 0.05f);
            velY += ((random(0, 100) / 1000.0f) - 0.05f);
            if (currentMode == MODE_WATCH) {  // nobody steers, so keep it catchable
                velX = constrain(velX, -0.4f, 0.4f);
                velY = constrain(velY, -0.4f, 0.4f);
            }
        }
        
        if (bricksRemaining <= 0) {
            playWinAnimation();
            resetLevel();
            GameSound::play(GameSound::BreakoutStart);
            return; 
        }
    }
       
}

// =========================================================================
//                          WATCH: THE CUBE PLAYS
// =========================================================================
// Where a ball will be after this many frames, bouncing off the walls.
float Breakout::landing(float pos, float vel, float frames, float span) {
    float p = fmodf(pos + vel * frames, 2.0f * span);
    if (p < 0.0f) p += 2.0f * span;
    return p > span ? 2.0f * span - p : p;
}

// The paddle heads for where the ball will come down, at most a little faster
// than a gamepad can push it, and meets it a little off center so the angles
// keep changing. It launches a new ball after a short wait.
void Breakout::autoPlay() {
    static uint32_t restMs = 0;
    static float aimX = 0.0f, aimY = 0.0f;
    static bool falling = false;
    float tx, ty;
    if (!ballInPlay) {
        if (!restMs) restMs = millis();
        if (millis() - restMs > 300) {
            restMs = 0;
            ballInPlay = true;
            velZ = 0.20f;
            velX = (random(0, 100) / 1000.0f) - 0.05f;
            velY = (random(0, 100) / 1000.0f) - 0.05f;
        }
        return;
    }
    if (velZ < 0.0f) {
        if (!falling) {  // a new aim for each fall
            falling = true;
            aimX = random(-120, 121) / 100.0f;
            aimY = random(-120, 121) / 100.0f;
        }
        const float frames = (ballZ - 1.0f) / -velZ;
        tx = landing(ballX, velX, frames, RNDR_X - 2.0f) + 1.0f - PADDLE / 2.0f + aimX;
        ty = landing(ballY, velY, frames, RNDR_Y - 2.0f) + 1.0f - PADDLE / 2.0f + aimY;
    } else {
        falling = false;
        tx = ballX + 1.0f - PADDLE / 2.0f;  // follow lazily on the way up
        ty = ballY + 1.0f - PADDLE / 2.0f;
    }
    const float step = 0.5f;
    paddleX += constrain(tx - paddleX, -step, step);
    paddleY += constrain(ty - paddleY, -step, step);
    if (paddleX < 0.0f) paddleX = 0.0f;
    if (paddleX > RNDR_X - PADDLE) paddleX = RNDR_X - PADDLE;
    if (paddleY < 0.0f) paddleY = 0.0f;
    if (paddleY > RNDR_Y - PADDLE) paddleY = RNDR_Y - PADDLE;
}

// =========================================================================
//                          THE WIN REWARD
// =========================================================================
void Breakout::playWinAnimation() {
    struct Particle { 
        float x, y, z; 
        float vx, vy, vz; 
        CRGB color; 
    };
    
    // In the shared arena: 4.2 KB on the stack left almost nothing spare.
    // The bricks there are all gone, and resetLevel() rebuilds them after.
    const int NUM_PARTICLES = 150;
    static_assert(sizeof(Particle) * 150 <= SHARED_APP_MEMORY_BYTES, "win particles fit the arena");
    Particle *const particles = reinterpret_cast<Particle *>(SharedAppMemory);

    for (int i = 0; i < NUM_PARTICLES; i++) {
        particles[i].x = (random8() / 255.0f) * RNDR_X;
        particles[i].y = (random8() / 255.0f) * RNDR_Y;
        particles[i].z = 12.0f + (random8() / 255.0f) * 4.0f; 

        particles[i].vx = (random(0, 300) - 150) / 100.0f;
        particles[i].vy = (random(0, 300) - 150) / 100.0f;
        particles[i].vz = (random(0, 300) - 150) / 100.0f + 0.8f; 

        particles[i].color = ColorFromPalette(PartyColors_p, random8(), 255, NOBLEND);
    }

    clearAll();
    for(int x = 0; x < RNDR_X; x++) {
        for(int y = 0; y < RNDR_Y; y++) {
            for(int z = 12; z < 16; z++) {
                setVoxel(x, y, z, CRGB::White);
            }
        }
    }
    showCube();
    delay(300); 

    uint32_t start = millis();
    while (millis() - start < 4500) { 
        clearAll();
        bool anyAlive = false;

        for (int i = 0; i < NUM_PARTICLES; i++) {
            if (particles[i].z >= -1.0f) { 
                anyAlive = true;

                particles[i].vx *= 0.92f;
                particles[i].vy *= 0.92f;
                particles[i].vz *= 0.92f;
                particles[i].vz -= 0.06f; 

                particles[i].x += particles[i].vx;
                particles[i].y += particles[i].vy;
                particles[i].z += particles[i].vz;

                int ix = (int)roundf(particles[i].x);
                int iy = (int)roundf(particles[i].y);
                int iz = (int)roundf(particles[i].z);

                if (ix >= 0 && ix < RNDR_X && iy >= 0 && iy < RNDR_Y && iz >= 0 && iz < RNDR_Z) {
                    setVoxel(ix, iy, iz, particles[i].color);
                }
            }
        }
        showCube();
        delay(15);
        
        if (!anyAlive) break; 
    }
}

// =========================================================================
//                          RENDER LOOPS
// =========================================================================
void Breakout::drawFrame() {
    clearAll();

    // 1. Draw 4 Layers of Bricks (Z = 12 to 15)
    for(int z = 12; z <= 15; z++) {
        CRGB baseColor = BRICK_COLORS[z - 12];
        for(int x = 0; x < RNDR_X; x++) {
            for(int y = 0; y < RNDR_Y; y++) {
                if (bricks[x][y][z]) {
                    setVoxel(x, y, z, baseColor);
                }
            }
        }
    }

    // 2. Draw Block Explosions 
    for(int i = 0; i < explosionCount; ) {
        uint32_t age = millis() - explosions[i].startTime;
        
        if (age < 150) {
            setVoxel(explosions[i].x, explosions[i].y, explosions[i].z, CRGB::White);
            i++;
        } else if (age < 2000) { 
            uint8_t hue = (age / 4) % 256; 
            setVoxel(explosions[i].x, explosions[i].y, explosions[i].z, CHSV(hue, 255, 255));
            i++;
        } else {
            explosions[i] = explosions[explosionCount - 1];
            explosionCount--;
        }
    }

    // 3. Draw the Green Paddle 
    int pX = (int)paddleX;
    int pY = (int)paddleY;
    for(int px = 0; px < PADDLE; px++) {
        for(int py = 0; py < PADDLE; py++) {
            setVoxel(pX + px, pY + py, 0, CRGB::Green);
        }
    }

    // 4. Draw 2x2x2 White Ball
    for(int dx=0; dx<2; dx++) {
        for(int dy=0; dy<2; dy++) {
            for(int dz=0; dz<2; dz++) {
                setVoxel((int)ballX + dx, (int)ballY + dy, (int)ballZ + dz, CRGB::White);
            }
        }
    }
}

void Breakout::run() {
    if (!runSubMenu()) return; 

    resetLevel();
    GameSound::play(GameSound::BreakoutStart);
    uint32_t lastFrame = 0;
    const uint32_t FRAME_DELAY = 16; 

    while (true) {
        if (millis() - lastFrame >= FRAME_DELAY) {
            
            GamepadState p1 = RemoteInputs::gamepad (ROLE_MASTER);
            GamepadState p2 = RemoteInputs::gamepad (ROLE_PLAYER_2);
            GamepadState activePad = p1.connected ? p1 : p2; 
            
            if (activePad.connected && activePad.miscButtons) {
                break;
            }

            if (currentMode == MODE_WATCH) {
#if CUBINA_WEB_REMOTE
                WebRemote::keepWatching();
#endif
                // Three small steps a frame, so nothing is skipped over.
                for (int i = 0; i < 3; ++i) { autoPlay(); updatePhysics(); }
            } else {
                handleInput(activePad);
                updatePhysics();
            }
            drawFrame();
            
            showCube(); 
            lastFrame = millis();
        }
    }
}

void Breakout::renderIcon(TextureState& tex) {
    const int midX = RNDR_X / 2, midY = RNDR_Y / 2;
    for(int px = 0; px < PADDLE; px++) {
        for(int py = 0; py < PADDLE; py++) {
            setVoxel(midX - PADDLE / 2 + px, midY - PADDLE / 2 + py, 0, CRGB::Green);
        }
    }
    
    for(int dx=0; dx<2; dx++) {
        for(int dy=0; dy<2; dy++) {
            for(int dz=0; dz<2; dz++) {
                setVoxel(midX - 1 + dx, midY - 1 + dy, 4 + dz, CRGB::White);
            }
        }
    }

    for (int z = 12; z <= 15; z++) {
        CRGB layerColor = BRICK_COLORS[z - 12];
        for (int x = 0; x < RNDR_X; x++) {
            for (int y = 0; y < RNDR_Y; y++) {
                setVoxel(x, y, z, layerColor);
            }
        }
    }
}