#pragma once
#include "TestDemo.h"
#include "CubeCore.h"
#include "Easing.h"
#include "TextureEngine.h"
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"

typedef void (*DrawShapeFunc)(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground, float aspectZ);

enum Orientation { AXIS_X = 0, AXIS_Y = 1, AXIS_Z = 2 };

enum ShapeType {
    SHAPE_BOX, SHAPE_SPHERE, SHAPE_OVOID, SHAPE_TETRAHEDRON, SHAPE_OCTAHEDRON, 
    SHAPE_MERKABA, SHAPE_TORUS, SHAPE_CYLINDER, SHAPE_HEMISPHERES, SHAPE_HOURGLASS
};

namespace ShapeTiming {
    // In this file moveMs is the time one step of a move takes, on the clock:
    // half a light of radius when growing, one light when springing.
    inline uint32_t expansionHoldMs(uint32_t moveMs) {
        return moveMs * 3;
    }
}

// Artistic sequence only; shape coverage remains in GeometryEngine.
namespace TetrahedronCompanions {
    struct Frame {
        float main, companions, eight;
        bool inverted;
        unsigned stage;
    };
    inline Frame sample(float seconds, float mainSeconds, uint32_t moveMs, bool sequential = false,
                        bool alternateEight = false) {
        const float companionSeconds = .8f * mainSeconds;
        const float holdSeconds = ShapeTiming::expansionHoldMs(moveMs) * .001f;
        const float cycle = 2 * mainSeconds + 2 * companionSeconds + holdSeconds + (sequential ? 0 : holdSeconds);
        const unsigned visit = unsigned(floorf(seconds / cycle));
        float t = seconds - visit * cycle;
        // Only the simultaneous, merkaba-like companion audition pauses with
        // the central tetrahedron fully drawn before the side pieces appear.
        if (!sequential && t >= mainSeconds) {
            if (t < mainSeconds + holdSeconds) return {1, 0, 0, bool(visit % 2), 1};
            t -= holdSeconds;
        }
        const float durations[5] = {
            mainSeconds, sequential ? mainSeconds : companionSeconds, sequential ? companionSeconds : holdSeconds,
            sequential ? holdSeconds : companionSeconds, sequential ? companionSeconds : mainSeconds};
        unsigned stage = 0;
        while (stage < 4 && t >= durations[stage]) t -= durations[stage++];
        const float progress = Easing::smoothStep(t / durations[stage]);
        Frame result{0, 0, 0, bool(visit % 2), stage};
        if (sequential) {
            if (stage == 0)
                result.main = progress;
            else if (stage == 1)
                result.main = 1 - progress;
            else if (stage == 2)
                result.companions = progress;
            else if (stage == 3)
                result.companions = 1;
            else
                result.companions = 1 - progress;
        } else {
            if (stage == 0)
                result.main = progress;
            else if (stage == 4)
                result.main = 1 - progress;
            else{
                result.main = 1;
                result.companions = stage == 1 ? progress : stage == 2 ? 1 : 1 - progress;
            }
        }
        // The eight-corner audition chooses four or eight on successive
        // central-tetrahedron cycles, rather than drawing both groups in one.
        if (sequential && alternateEight && visit % 2) {
            result.eight = result.companions;
            result.companions = 0;
        }
        return result;
    }
}

class Shapes {
    friend class Boxes;
    friend class Balls;

public:

    struct FrameControl {
        // May update the texture. Return a multiplier for this frame's
        // rotation advance, with 1.0 preserving the normal rate.
        float (*update)(TextureState &, uint32_t deltaMs, void *state);
        bool (*keepRunning)();
        void *state;
        void (*drawOverlay)(void *state);
    };

private:
static RenderMode applyShapeRenderHacks(ShapeType shape, RenderMode rMode) {
        // If it's not a wireframe, let it pass untouched
        if (rMode != RENDER_WIREFRAME) return rMode;

        // If it is a curved shape, forcibly override the wireframe request to Solid
        if (shape == SHAPE_SPHERE || shape == SHAPE_OVOID || 
            shape == SHAPE_TORUS || shape == SHAPE_CYLINDER ||
            shape == SHAPE_HEMISPHERES || shape == SHAPE_HOURGLASS) { // <-- Added Hourglass
            return RENDER_SOLID; 
        }

        return rMode; // Boxes, Tetrahedrons, and Octahedrons pass through safely
}
    static CRGBPalette16 applyShapeColorHacks(ShapeType shape, CRGBPalette16 pal, ShaderMode sMode) {
        if (sMode == MODE_SOLID || sMode == MODE_SPATIAL_GRADIENT) {
            bool isWhite = (pal[0] == CRGB(CRGB::White));
            bool isGray  = (pal[0] == CRGB(CRGB::Gray));
            
            if (isWhite) {
                // Only Merkaba is allowed to use White
                if (shape == SHAPE_MERKABA) return PaletteUtils::getMerkabaPalette(true);
                return CRGBPalette16(PaletteUtils::getRandomVibrantColor());
            }
            
            if (isGray) {
                if (shape == SHAPE_MERKABA) return PaletteUtils::getMerkabaPalette(false);
                // The universal dynamic contrast hook
                if (shape == SHAPE_HEMISPHERES) {
                    return PaletteUtils::mirrorShapeEnds(PaletteUtils::getDynamicContrastPalette(CRGB::Gray));
                }
                if (shape == SHAPE_OCTAHEDRON || shape == SHAPE_MERKABA || shape == SHAPE_CYLINDER ||
                    shape == SHAPE_HOURGLASS) {
                    return PaletteUtils::getDynamicContrastPalette(CRGB::Gray);
                }
                return CRGBPalette16(PaletteUtils::getRandomVibrantColor());
            }
        }
        return pal; 
    }
    
    // ==========================================
    // Master directors (Transform Path)
    // ==========================================
    static void animateStaticShape(DrawShapeFunc drawFunc, float fixedRadius, uint32_t durationMs, RenderMode rMode,
                                   ShaderMode sMode, CRGBPalette16 pal, bool rotate = false, float tumbleSpeed = 1.0f,
                                   float customX = 0, float customY = 0, float customZ = 0, bool stretch = false,
                                   const FrameControl *frameControl = nullptr) {
        uint32_t startTime = millis();
        uint32_t lastFrameTime = millis();
        
        float geomPhase = 0.0f; 
        float aspectZ = stretch ? ((RNDR_Z > RNDR_X) ? (RNDR_CZ / RNDR_CX) : 1.0f) : 1.0f;
        
        TextureState tex(sMode, pal, 1.0f);

        while (frameControl ? frameControl->keepRunning() :
               TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis();
            uint32_t deltaMs = now - lastFrameTime;
            lastFrameTime = now;
            
            const float rate = frameControl ? frameControl->update(tex, deltaMs, frameControl->state) : 1.0f;
            geomPhase += 0.2f * deltaMs * rate;

            clearAll();
            const auto angles = rotate ? GeometryEngine::tumbleAngles(geomPhase, tumbleSpeed) :
                GeometryEngine::Point3{tumbleSpeed == 0.0f ? customX : geomPhase * customX,
                                       tumbleSpeed == 0.0f ? customY : geomPhase * customY,
                                       tumbleSpeed == 0.0f ? customZ : geomPhase * customZ};
            drawFunc(RNDR_CX, RNDR_CY, RNDR_CZ, fixedRadius, rMode, tex,
                     angles.x, angles.y, angles.z, true, aspectZ);
            if (frameControl && frameControl->drawOverlay) frameControl->drawOverlay(frameControl->state);
            showCube();
            
            tex.advance(deltaMs);
            yield();
        }
    }

    static void animateExpandingCollapsingBase(DrawShapeFunc drawFunc, float maxRadius, uint32_t durationMs,
                                               RenderMode rMode, ShaderMode sMode, uint32_t moveMs, CRGBPalette16 pal,
                                               bool rotate = false, float tumbleSpeed = 1.0f, float customX = 0,
                                               float customY = 0, float customZ = 0, bool stretch = false) {
        uint32_t startTime = millis();
        uint32_t lastFrameTime = millis();
        uint32_t holdStartTime = 0;
        
        float currentRadius = 0.0f, radiusDir = 1.0f;
        bool holding = false;
        float geomPhase = 0.0f;
        float aspectZ = stretch ? ((RNDR_Z > RNDR_X) ? (RNDR_CZ / RNDR_CX) : 1.0f) : 1.0f;

        TextureState tex(sMode, pal, 0.8f);

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            clearAll();
            uint32_t now = millis();
            uint32_t deltaMs = now - lastFrameTime;
            lastFrameTime = now;

            if (holding) {
                if (now - holdStartTime > ShapeTiming::expansionHoldMs(moveMs)) {
                    holding = false;
                    radiusDir = -1.0f;
                }
            } else {
                currentRadius += radiusDir * (0.5f / (float)moveMs) * (float)deltaMs;
                if (currentRadius >= maxRadius) { currentRadius = maxRadius; holding = true; holdStartTime = now; }
                else if (currentRadius <= 0.0f) { currentRadius = 0.0f; radiusDir = 1.0f; }
            }

            geomPhase += 0.2f * (float)deltaMs;

            float rx = rotate ? geomPhase * (0.5f * tumbleSpeed) : (tumbleSpeed == 0.0f ? customX : geomPhase * customX);
            float ry = rotate ? geomPhase * (0.8f * tumbleSpeed) : (tumbleSpeed == 0.0f ? customY : geomPhase * customY);
            float rz = rotate ? geomPhase * (0.3f * tumbleSpeed) : (tumbleSpeed == 0.0f ? customZ : geomPhase * customZ);

            drawFunc(RNDR_CX, RNDR_CY, RNDR_CZ, currentRadius, rMode, tex, rx, ry, rz, true, aspectZ);
            
            showCube();
            tex.advance(deltaMs);
            yield(); 
        }
    }

    // Crisp tetrahedron wireframes, for tetrahedra that grow
    // without turning. Their edges are cube-edge or exact 45 degree lines, so
    // anti-aliasing only added a half-bright copy beside each edge and made
    // small ones flash as blobs. Every edge is one light thick, at full
    // brightness, between whole lights. (The deck only tumbles it filled.)
    static void drawCrispEdges(const int (&v)[4][3],const TextureState& texture){
        for(unsigned i=0;i<4;++i)for(unsigned j=i+1;j<4;++j){
            const int dx=v[j][0]-v[i][0],dy=v[j][1]-v[i][1],dz=v[j][2]-v[i][2];
            const int lights=max(1,int(max(abs(dx),max(abs(dy),abs(dz)))));
            for(int n=0;n<=lights;++n){
                const float t=float(n)/lights;
                const int x=v[i][0]+int(lroundf(dx*t)),y=v[i][1]+int(lroundf(dy*t)),z=v[i][2]+int(lroundf(dz*t));
                if(x<0||y<0||z<0||x>=RNDR_X||y>=RNDR_Y||z>=RNDR_Z)continue;
                setVoxel(x,y,z,texture.getColor(x,y,z));
            }
        }
    }
    // Lights from the center to the corner, less the half light that puts an
    // even canvas's center between two lights.
    static int crispReach(float radius) { return max(0, int(lroundf(radius - .5f))); }

    // Same signature as GeometryEngine::drawTetrahedron. rotZ is 0 or 90 (the
    // inverted tetrahedron); there is no other rotation.
    static void drawCrispTetrahedron(float, float, float, float radius, RenderMode, const TextureState &texture, float,
                                     float, float rotZ, bool eraseBackground, float aspectZ) {
        if (eraseBackground) clearAll();
        if (radius <= 0) return;
        const float mirror = rotZ > 45 ? -1 : 1, reach = crispReach(radius) + .5f,
                    reachZ = crispReach(radius * aspectZ) + .5f;
        static constexpr int8_t signs[4][3] = {{1, 1, 1}, {1, -1, -1}, {-1, 1, -1}, {-1, -1, 1}};
        int v[4][3];
        for (unsigned i = 0; i < 4; ++i) {
            v[i][0] = lroundf(RNDR_CX + mirror * signs[i][0] * reach);
            v[i][1] = lroundf(RNDR_CY + signs[i][1] * reach);
            v[i][2] = lroundf(RNDR_CZ + signs[i][2] * reachZ);
        }
        drawCrispEdges(v, texture);
    }

    // A tetrahedron growing out of cube corner `sx..sz` (-1 or 1), starting as
    // that single light; `grown` is 0..1. A companion is regular and stops one
    // light short of the companion across the cube. A corner pyramid has its
    // other three corners on the cube's edges and grows to the far corners.
    static void drawCrispCorner(float sx, float sy, float sz, float maxRadius, float grown, bool pyramid,
                                const TextureState &texture, float aspectZ) {
        const int reach = crispReach(maxRadius), reachZ = crispReach(maxRadius * aspectZ);
        const int side = lroundf((pyramid ? 2 * reach + 1 : reach) * grown),
                  sideZ = lroundf((pyramid ? 2 * reachZ + 1 : reachZ) * grown);
        const int corner[3] = {int(lroundf(RNDR_CX + sx * (reach + .5f))), int(lroundf(RNDR_CY + sy * (reach + .5f))),
                               int(lroundf(RNDR_CZ + sz * (reachZ + .5f)))};
        const int in[3] = {int(-sx) * side, int(-sy) * side, int(-sz) * sideZ};
        int v[4][3];
        for (unsigned i = 0; i < 4; ++i)
            for (unsigned axis = 0; axis < 3; ++axis)
                v[i][axis] = corner[axis] + (i && (axis == i - 1) == pyramid ? in[axis] : 0);
        drawCrispEdges(v, texture);
    }
    static void drawCrispPyramids(float maxRadius, float grown, bool inverted, bool eight, const TextureState &texture,
                                  float aspectZ) {
        for (int x : {-1, 1})
            for (int y : {-1, 1})
                for (int z : {-1, 1}) {
                    if (!eight && x * y * z == (inverted ? -1 : 1)) continue; // The tetrahedron's own corners.
                    drawCrispCorner(x, y, z, maxRadius, grown, true, texture, aspectZ);
                }
    }

    static void animateTetrahedronCompanionsInternal(uint32_t durationMs, RenderMode mode, ShaderMode shader,
                                                     uint32_t moveMs, const CRGBPalette16 &palette, float maxRadius,
                                                     bool stretch, bool fillVoids = false,
                                                     GeometryEngine::CornerPyramidMode eightMode =
                                                         GeometryEngine::CornerPyramidMode::FourCorners) {
        const float aspectZ = stretch && RNDR_Z > RNDR_X ? RNDR_CZ / RNDR_CX : 1.f;
        const float mainSeconds = max(.20f, 2 * maxRadius * max(uint32_t(1), moveMs) * .001f);
        TextureState centerTexture(shader, palette, 1.f);
        const uint32_t start = millis();
        uint32_t previous = start;
        const char *label = !fillVoids                                                    ? "Tetrahedron Companions"
                            : eightMode == GeometryEngine::CornerPyramidMode::FourCorners ? "Tetrahedron Gap Fill"
                                                                                          : "Tetra Gap Fill 8 Corners";
        Serial.printf("%s | Same palette and shader throughout\n",label);
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - start), durationMs)) {
            const uint32_t now = millis(), dt = now - previous;
            previous = now;
            centerTexture.advance(dt);
            const auto frame =
                TetrahedronCompanions::sample(uint32_t(now - start) * .001f, mainSeconds, moveMs, fillVoids,
                                              eightMode != GeometryEngine::CornerPyramidMode::FourCorners);
            // Both center and companions use this same evolving material.
            clearAll();
            const float angle = frame.inverted ? 90.f : 0.f;
            const bool crisp = mode == RENDER_WIREFRAME;
            if (frame.main > 0)
                (crisp ? drawCrispTetrahedron
                       : GeometryEngine::drawTetrahedron)(RNDR_CX, RNDR_CY, RNDR_CZ, maxRadius * frame.main, mode,
                                                          centerTexture, 0, 0, angle, false, aspectZ);
            if (crisp && fillVoids && frame.companions > 0)
                drawCrispPyramids(maxRadius, frame.companions, frame.inverted, false, centerTexture, aspectZ);
            else if (fillVoids && frame.companions > 0)
                GeometryEngine::drawTetrahedronCornerPyramids(maxRadius, frame.companions, frame.inverted,
                                                              centerTexture, aspectZ,
                                                              GeometryEngine::CornerPyramidMode::FourCorners, mode);
            if (!fillVoids && frame.companions > 0) {
                const GeometryEngine::Point3 corners[4] = {{-1, -1, -1}, {-1, 1, 1}, {1, -1, 1}, {1, 1, -1}};
                const float radius = maxRadius * .5f * frame.companions;
                for (unsigned i = 0; i < 4; ++i) {
                    const float x = frame.inverted ? -corners[i].x : corners[i].x;
                    if (crisp) {
                        drawCrispCorner(x, corners[i].y, corners[i].z, maxRadius, frame.companions, false,
                                        centerTexture, aspectZ);
                        continue;
                    }
                    // Keep the outer vertex anchored to its unused cube corner;
                    // its opposite face advances toward the central tetrahedron.
                    const float inset = maxRadius - radius;
                    GeometryEngine::drawTetrahedron(RNDR_CX + x * inset, RNDR_CY + corners[i].y * inset,
                                                    RNDR_CZ + corners[i].z * inset * aspectZ, radius, mode,
                                                    centerTexture, 0, 0, frame.inverted ? 0.f : 90.f, false, aspectZ);
                }
            }
            if (crisp && frame.eight > 0)
                drawCrispPyramids(maxRadius, frame.eight, frame.inverted,
                                  eightMode == GeometryEngine::CornerPyramidMode::EightCorners, centerTexture, aspectZ);
            else if (frame.eight > 0)
                GeometryEngine::drawTetrahedronCornerPyramids(maxRadius, frame.eight, frame.inverted, centerTexture,
                                                              aspectZ, eightMode, mode);
            showCube();
            yield();
        }
    }

    static void animateExpandingCollapsingBoxInternal(uint32_t durationMs, RenderMode rMode, ShaderMode sMode,
                                                      uint32_t moveMs, CRGBPalette16 pal, bool stretch) {
        uint32_t startTime = millis();
        uint32_t lastStepTime = millis();
        uint32_t lastFrameTime = millis();
        uint32_t holdStartTime = 0;
        
        int currentStepZ = 0;
        int stepDir = 1;
        bool holding = false;

        int cx1 = (RNDR_X - 1) / 2, cx2 = RNDR_X / 2;
        int cy1 = (RNDR_Y - 1) / 2, cy2 = RNDR_Y / 2;
        int cz1 = (RNDR_Z - 1) / 2, cz2 = RNDR_Z / 2;
        
        int maxStepZ;
        #ifdef TARGET_2026_CUBOID
            maxStepZ = stretch ? (RNDR_Z / 2) : (RNDR_X / 2);
        #else
            maxStepZ = RNDR_X / 2;
        #endif

        TextureState tex(sMode, pal, 0.8f);

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis();
            uint32_t deltaMs = now - lastFrameTime;
            lastFrameTime = now;

            clearAll();

            // 1. The snappy integer timer
            if (holding) {
                if (now - holdStartTime > (moveMs * 3)) { // Hold briefly at max size
                    holding = false; 
                    stepDir = -1; 
                    lastStepTime = now;
                }
            } else {
                if (now - lastStepTime >= moveMs) {
                    currentStepZ += stepDir;
                    lastStepTime = now;

                    if (currentStepZ >= maxStepZ) { 
                        currentStepZ = maxStepZ; 
                        holding = true; 
                        holdStartTime = now; 
                    }
                    else if (currentStepZ <= 0) { 
                        currentStepZ = 0; 
                        stepDir = 1; 
                    }
                }
            }

            // 2. Geometry scaling
            int stepX = currentStepZ;
            int stepY = currentStepZ;

            #ifdef TARGET_2026_CUBOID
                if (stretch) { 
                    // Mathematically map the vertical step to the horizontal bounds perfectly
                    stepX = (currentStepZ * (RNDR_X / 2)) / (RNDR_Z / 2);
                    stepY = stepX; 
                }
            #endif

            // 3. Apply grid bounds
            uint8_t x0 = max(0, cx1 - stepX), x1 = min((int)RNDR_X - 1, cx2 + stepX);
            uint8_t y0 = max(0, cy1 - stepY), y1 = min((int)RNDR_Y - 1, cy2 + stepY);
            uint8_t z0 = max(0, cz1 - currentStepZ), z1 = min((int)RNDR_Z - 1, cz2 + currentStepZ);

            // 4. Render
            GeometryEngine::drawFastBox(x0, y0, z0, x1, y1, z1, rMode, tex);
            
            showCube();
            tex.advance(deltaMs); 
            yield(); 
        }
    }

    static void animateSpringBase(DrawShapeFunc drawFunc, float radius, uint32_t durationMs, RenderMode rMode,
                                  ShaderMode sMode, uint32_t moveMs, CRGBPalette16 pal, bool rotate = false,
                                  float tumbleSpeed = 1.0f, float customX = 0, float customY = 0, float customZ = 0,
                                  bool stretch = false) {
        uint32_t startTime = millis();
        uint32_t lastFrameTime = millis();
        
        float aspectZ = stretch ? ((RNDR_Z > RNDR_X) ? (RNDR_CZ / RNDR_CX) : 1.0f) : 1.0f;
        float currentZ = RNDR_CZ; 
        float zDir = 1.0f; 
        float geomPhase = 0.0f;

        TextureState tex(sMode, pal, 0.8f);

        auto isBlank = []() -> bool {
            for (uint8_t x = 0; x < RNDR_X; x++) {
                for (uint8_t y = 0; y < RNDR_Y; y++) {
                    for (uint8_t z = 0; z < RNDR_Z; z++) {
                        CRGB c = getVoxel(x, y, z);
                        if (c.r > 0 || c.g > 0 || c.b > 0) return false; 
                    }
                }
            }
            return true; 
        };

        while(true) {
            clearAll();
            drawFunc(RNDR_CX, RNDR_CY, currentZ, radius, rMode, tex, customX, customY, customZ, true, aspectZ);
            if (isBlank()) {
                currentZ += 0.5f; 
                break;
            }
            currentZ -= 0.5f;
            if (currentZ < -50.0f) { currentZ = 0.0f; break; } 
        }

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis();
            uint32_t deltaMs = now - lastFrameTime;
            lastFrameTime = now;

            float moveSpeed = (moveMs > 0) ? (1.0f / (float)moveMs) : 0.1f;
            float nextZ = currentZ + (zDir * moveSpeed * (float)deltaMs);

            geomPhase += 0.2f * (float)deltaMs;

            float rx = rotate ? geomPhase * (0.5f * tumbleSpeed) : (tumbleSpeed == 0.0f ? customX : geomPhase * customX);
            float ry = rotate ? geomPhase * (0.8f * tumbleSpeed) : (tumbleSpeed == 0.0f ? customY : geomPhase * customY);
            float rz = rotate ? geomPhase * (0.3f * tumbleSpeed) : (tumbleSpeed == 0.0f ? customZ : geomPhase * customZ);
            
            clearAll();
            drawFunc(RNDR_CX, RNDR_CY, nextZ, radius, rMode, tex, rx, ry, rz, true, aspectZ);
            
            if (isBlank()) {
                zDir = (nextZ > RNDR_CZ) ? -1.0f : 1.0f;
                clearAll();
                drawFunc(RNDR_CX, RNDR_CY, currentZ, radius, rMode, tex, rx, ry, rz, true, aspectZ);
            } else {
                currentZ = nextZ;
            }
            
            showCube();
            tex.advance(deltaMs);
            yield(); 
        }
    }

    struct ShapeConfig { DrawShapeFunc drawFunc; float staticRadius; float expandMaxRadius; float tumbleRadius; };

    static ShapeConfig getShapeConfig(ShapeType shape) {
        #ifdef TARGET_2026_CUBOID
            switch (shape) {
            case SHAPE_SPHERE:      return {(DrawShapeFunc)GeometryEngine::drawSphere, 3.5f, 4.0f, 3.5f};
            case SHAPE_OVOID:       return {(DrawShapeFunc)GeometryEngine::drawOvoid, 3.0f, 3.5f, 3.0f}; 
            case SHAPE_TETRAHEDRON: return {(DrawShapeFunc)GeometryEngine::drawTetrahedron, 4.0f, 4.0f, 3.5f};
            case SHAPE_OCTAHEDRON:  return {(DrawShapeFunc)GeometryEngine::drawOctahedron, 4.5f, 4.5f, 4.0f};
            case SHAPE_MERKABA:     return {(DrawShapeFunc)GeometryEngine::drawMerkaba, 3.5f, 3.5f, 3.5f};
            case SHAPE_TORUS:       return {(DrawShapeFunc)GeometryEngine::drawTorus, 3.0f, 3.0f, 3.0f};
            case SHAPE_CYLINDER:    return {GeometryEngine::drawCylinder, 3.5f, 3.5f, 3.5f};
            case SHAPE_HEMISPHERES: return {(DrawShapeFunc)GeometryEngine::drawHemisphereHourglass, 3.5f, 3.5f, 3.5f};
            case SHAPE_BOX:         return {(DrawShapeFunc)GeometryEngine::drawBox, 3.5f, 4.0f, 3.5f};
            case SHAPE_HOURGLASS: return {(DrawShapeFunc)GeometryEngine::drawHourglass, 3.5f, 3.5f, 3.5f};
            default:                return {(DrawShapeFunc)GeometryEngine::drawSphere, 3.5f, 4.0f, 3.5f};
            }
        #else
            switch (shape) {
            // Sphere grows only to the faces (7.5), never past the cube (was 10).
            case SHAPE_SPHERE:      return {(DrawShapeFunc)GeometryEngine::drawSphere, 8.0f, 7.5f, 8.0f};
            case SHAPE_OVOID:       return {(DrawShapeFunc)GeometryEngine::drawOvoid, 6.0f, 8.0f, 6.0f};
            case SHAPE_TETRAHEDRON: return {(DrawShapeFunc)GeometryEngine::drawTetrahedron, 7.5f, 7.5f, 7.5f};
            case SHAPE_OCTAHEDRON:  return {(DrawShapeFunc)GeometryEngine::drawOctahedron, 10.5f, 10.5f, 8.5f};
            case SHAPE_MERKABA:     return {(DrawShapeFunc)GeometryEngine::drawMerkaba, 6.5f, 6.5f, 6.5f};
            case SHAPE_TORUS:       return {(DrawShapeFunc)GeometryEngine::drawTorus, 5.5f, 5.5f, 5.5f};
            case SHAPE_CYLINDER:    return {GeometryEngine::drawCylinder, 7.0f, 7.0f, 7.0f};
            case SHAPE_HEMISPHERES: return {(DrawShapeFunc)GeometryEngine::drawHemisphereHourglass, 7.5f, 7.5f, 7.5f};
            case SHAPE_BOX:         return {(DrawShapeFunc)GeometryEngine::drawBox, 7.5f, 7.5f, 7.5f};
            case SHAPE_HOURGLASS: return {(DrawShapeFunc)GeometryEngine::drawHourglass, 7.5f, 7.5f, 7.5f};
            default:                return {(DrawShapeFunc)GeometryEngine::drawSphere, 8.0f, 10.0f, 8.0f};
            }
        #endif
    }

public:
    // ==========================================
    // The 9 primary V2 APIS
    // ==========================================

    // --- animateStatic ---
    static void animateStatic(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGBPalette16 pal,
                              ShaderMode sMode, bool stretch = true) {
        pal = applyShapeColorHacks(shape, pal, sMode);
        rMode = applyShapeRenderHacks(shape, rMode);
        
        uint32_t startTime = millis();
        uint32_t lastFrame = millis();
        
        float aspectZ = stretch ? ((RNDR_Z > RNDR_X) ? (RNDR_CZ / RNDR_CX) : 1.0f) : 1.0f;
        
        ShapeConfig cfg = getShapeConfig(shape);
        float radius = cfg.staticRadius;
        float zOff = (shape == SHAPE_OCTAHEDRON) ? 45.0f : 0.0f;

        int cx1 = (RNDR_X - 1) / 2, cx2 = RNDR_X / 2;
        int cy1 = (RNDR_Y - 1) / 2, cy2 = RNDR_Y / 2;
        int cz1 = (RNDR_Z - 1) / 2, cz2 = RNDR_Z / 2;
        float boxRad = (RNDR_X > 4) ? (RNDR_X / 2.0f) : 3.5f;
        int stepX = (int)boxRad, stepY = stepX, stepZ = stepX;
        #ifdef TARGET_2026_CUBOID
            if (stretch) { stepZ = stepX * 2; }
        #endif
        uint8_t x0 = max(0, cx1 - stepX), x1 = min((int)RNDR_X - 1, cx2 + stepX);
        uint8_t y0 = max(0, cy1 - stepY), y1 = min((int)RNDR_Y - 1, cy2 + stepY);
        uint8_t z0 = max(0, cz1 - stepZ), z1 = min((int)RNDR_Z - 1, cz2 + stepZ);

        TextureState tex(sMode, pal, 1.0f);

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis();
            uint32_t deltaMs = now - lastFrame;
            lastFrame = now;

            clearAll();
            
            if (shape == SHAPE_BOX) {
                GeometryEngine::drawFastBox(x0, y0, z0, x1, y1, z1, rMode, tex);
            } else {
                cfg.drawFunc(RNDR_CX, RNDR_CY, RNDR_CZ, radius, rMode, tex, 0.0f, 0.0f, zOff, true, aspectZ);
            }

            showCube();
            tex.advance(deltaMs);
            // The colors run on the clock. A wait here only took frames away: Clouds
            // on the Box looked jerky with one.
            yield();
        }
    }
    //If you just pass an HTMLColorCode, it implies solid
    static void animateStatic(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGB::HTMLColorCode colorCode,
                              bool stretch = true) {
        animateStatic(shape, durationMs, rMode, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, stretch);
    }
    //If you just pass a ShaderMode for something like hiphotic, it implies an ignored palette
    static void animateStatic(ShapeType shape, uint32_t durationMs, RenderMode rMode, ShaderMode sMode,
                              bool stretch = true) {
        animateStatic(shape, durationMs, rMode, RainbowColors_p, sMode, stretch);
    }


    // --- animateExpandingCollapsing ---
    static void animateExpandingCollapsing(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGBPalette16 pal,
                                           ShaderMode sMode, uint32_t moveMs = 15, bool stretch = true) {
        pal = applyShapeColorHacks(shape, pal, sMode);
        rMode = applyShapeRenderHacks(shape, rMode);
        if (shape == SHAPE_BOX) { 
            animateExpandingCollapsingBoxInternal(durationMs, rMode, sMode, moveMs, pal, stretch); 
            return; 
        }
        ShapeConfig cfg = getShapeConfig(shape);
        if (shape == SHAPE_TETRAHEDRON) {
            const uint8_t treatment = random8(3); // Equal odds, once per expansion visit.
            Serial.printf("Tetrahedron | %s | %s\n",
                          treatment == 0   ? "Classic"
                          : treatment == 1 ? "Companions"
                                           : "Alternating four/eight corner fill",
                          rMode == RENDER_WIREFRAME ? "Wireframe" : "Filled");
            if (treatment) {
                animateTetrahedronCompanionsInternal(durationMs, rMode, sMode, moveMs, pal, cfg.expandMaxRadius,
                                                     stretch, treatment == 2,
                                                     treatment == 2 ? GeometryEngine::CornerPyramidMode::EightCorners
                                                                    : GeometryEngine::CornerPyramidMode::FourCorners);
                return;
            }
            if (rMode == RENDER_WIREFRAME) cfg.drawFunc = drawCrispTetrahedron;
        }
        float zOff = (shape == SHAPE_OCTAHEDRON) ? 45.0f : 0.0f;
        animateExpandingCollapsingBase(cfg.drawFunc, cfg.expandMaxRadius, durationMs, rMode, sMode, moveMs, pal, false,
                                       0.0f, 0.0f, 0.0f, zOff, stretch);
    }
    //If you just pass an HTMLColorCode, it implies solid
    static void animateExpandingCollapsing(ShapeType shape, uint32_t durationMs, RenderMode rMode,
                                           CRGB::HTMLColorCode colorCode, uint32_t moveMs = 15, bool stretch = true) {
        animateExpandingCollapsing(shape, durationMs, rMode, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, moveMs,
                                   stretch);
    }
    //If you just pass a ShaderMode for something like hiphotic, it implies an ignored palette
    static void animateExpandingCollapsing(ShapeType shape, uint32_t durationMs, RenderMode rMode, ShaderMode sMode,
                                           uint32_t moveMs = 15, bool stretch = true) {
        animateExpandingCollapsing(shape, durationMs, rMode, RainbowColors_p, sMode, moveMs, stretch);
    }

    // --- animateTumbling ---
    static void animateTumbling(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGBPalette16 pal,
                                ShaderMode sMode, float tumbleSpeed = 1.0f, bool stretch = true,
                                const FrameControl *frameControl = nullptr) {
        pal = applyShapeColorHacks(shape, pal, sMode);
        rMode = applyShapeRenderHacks(shape, rMode);
        ShapeConfig cfg = getShapeConfig(shape);
        animateStaticShape(cfg.drawFunc, cfg.tumbleRadius, durationMs, rMode, sMode, pal, true, tumbleSpeed, 0.0f, 0.0f,
                           0.0f, stretch, frameControl);
    }
    //If you just pass an HTMLColorCode, it implies solid
    static void animateTumbling(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGB::HTMLColorCode colorCode, float tumbleSpeed = 1.0f, bool stretch = true) {
        animateTumbling(shape, durationMs, rMode, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, tumbleSpeed, stretch);
    }
    //If you just pass a ShaderMode for something like hiphotic, it implies an ignored palette
    static void animateTumbling(ShapeType shape, uint32_t durationMs, RenderMode rMode, ShaderMode sMode, float tumbleSpeed = 1.0f, bool stretch = true) {
        animateTumbling(shape, durationMs, rMode, RainbowColors_p, sMode, tumbleSpeed, stretch);
    }

    // --- animateSpinning ---
    static void animateSpinning(ShapeType shape, uint32_t durationMs, float speed, RenderMode rMode, CRGBPalette16 pal,
                                ShaderMode sMode, bool stretch = true, const FrameControl *frameControl = nullptr) {
        pal = applyShapeColorHacks(shape, pal, sMode);
        rMode = applyShapeRenderHacks(shape, rMode);
        
        // Added SHAPE_MERKABA to the allow-list
        if (shape != SHAPE_OCTAHEDRON && shape != SHAPE_TORUS && shape != SHAPE_MERKABA) return;
        
        ShapeConfig cfg = getShapeConfig(shape);
        // Disables the 'rotate' flag and passes the explicit sz (Z-axis) speed
        animateStaticShape(cfg.drawFunc, cfg.tumbleRadius, durationMs, rMode, sMode, pal, false, 1.0f, 0, 0, speed,
                           stretch, frameControl);
    }
    //If you just pass an HTMLColorCode, it implies solid
    static void animateSpinning(ShapeType shape, uint32_t durationMs, float speed, RenderMode rMode, CRGB::HTMLColorCode colorCode, bool stretch = true) {
        animateSpinning(shape, durationMs, speed, rMode, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, stretch);
    }
    //If you just pass a ShaderMode for something like hiphotic, it implies an ignored palette
    static void animateSpinning(ShapeType shape, uint32_t durationMs, float speed, RenderMode rMode, ShaderMode sMode, bool stretch = true) {
        animateSpinning(shape, durationMs, speed, rMode, RainbowColors_p, sMode, stretch);
    }

       // --- animateSpring ---
    static void animateSpring(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGBPalette16 pal,
                              ShaderMode sMode, uint32_t moveMs = 15, bool stretch = false) {
        pal = applyShapeColorHacks(shape, pal, sMode);
        rMode = applyShapeRenderHacks(shape, rMode);
        ShapeConfig cfg = getShapeConfig(shape);
        DrawShapeFunc draw = cfg.drawFunc;
        if (shape == SHAPE_BOX) draw = (DrawShapeFunc)GeometryEngine::drawBox;
        animateSpringBase(draw, cfg.expandMaxRadius, durationMs, rMode, sMode, moveMs, pal, false, 0.0f, 0.0f, 0.0f,
                          stretch);
    }
    //If you just pass an HTMLColorCode, it implies solid
    static void animateSpring(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGB::HTMLColorCode colorCode,
                              uint32_t moveMs = 15, bool stretch = false) {
        animateSpring(shape, durationMs, rMode, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, moveMs, stretch);
    }
    //If you just pass a ShaderMode for something like hiphotic, it implies an ignored palette
    static void animateSpring(ShapeType shape, uint32_t durationMs, RenderMode rMode, ShaderMode sMode,
                              uint32_t moveMs = 15, bool stretch = false) {
        animateSpring(shape, durationMs, rMode, RainbowColors_p, sMode, moveMs, stretch);
    }
};
