#include "TestDemo.h"
#include "CubeCore.h"
#include "SpacerCheck.h"
#include "Balls.h"
#include "Boxes.h"
#include "Patterns.h"
#include "Swirls.h"
#include "Explosions.h"
#include "EyeOfSauron.h"
#include "Flows.h"
#include "Planes.h"
#include "Letters.h"
#include "Icons.h"
#include "Games/Rubiks.h"
#include "GeometryEngine.h"
#include "TextureEngine.h"
#include "Games/Tetris.h"
#include "Shapes.h"
#include "Surfaces.h"
#include "Kaleidoscope.h"
#include "ShapeMorph.h"
#include "SculptureBurst.h"
#include "SpringSculpture.h"
#include "PaletteReview.h"
#include "Streamers.h"
#if CUBINA_WEB_REMOTE
#include "WebRemote.h"
#include "ShowMode.h"
#endif

// =========================================================================================
// ⚙️ internal engine state & dictionaries (Completely Hidden from main.cpp)
// =========================================================================================
namespace {
    const float SLOW_10 = 1.10f;
    const float SLOW_20 = 1.20f;
    const float SLOW_25 = 1.25f;
    const float SLOW_30 = 1.30f;
    const float SLOW_33 = 1.33f;
    const float SLOW_40 = 1.40f;
    const float SLOW_50 = 1.50f;

    // Speed. The first word of a name says how the number moves a card (see
    // docs/architecture/GRAPHICS.md, "Speed"):
    //   RATE_          distance per second, on the clock. Bigger = faster.
    //   MOVE_MS_       time one step of a move takes, on the clock. Bigger = slower.
    //   FRAME_WAIT_MS_ pause after every frame; only the scrolling text and icons.
    //                  They move one light per frame. Bigger = slower.
    //   FRAME_STEP_    change per frame; only Color Twinkles. Bigger = faster.
    // Use RATE_ or MOVE_MS_ for new cards: they stay smooth at every speed.
    #ifdef HARDWARE_BURNCUBE
        const float RATE_SCALE       = 0.5f; // Half the distance (RATE_, FRAME_STEP_).
        const float MOVE_TIME_SCALE  = 2.0f; // Twice the time, just as smooth.
    #else
        const float RATE_SCALE       = 1.0f;
        const float MOVE_TIME_SCALE  = 1.0f;
    #endif

    // The frame wait that plays a card at `percent` % of its speed with waitMs.
    // Sending a frame takes about 17 ms on both cubes, so the wait alone must
    // shrink by more than the percentage.
    constexpr uint32_t frameWaitAt(uint32_t waitMs, uint32_t percent) {
        return ((waitMs + 17) * 100 + percent / 2) / percent - 17;
    }

    // A speed-up asked for on the BurnCube only; the desktop cube stays at 100%.
    constexpr uint32_t burnCubePercent(uint32_t percent) {
        #ifdef HARDWARE_BURNCUBE
        return percent;
        #else
        return 100;
        #endif
    }

    // A number of its own for each cube.
    constexpr float perCube(float desktop, float burnCube) {
        #ifdef HARDWARE_BURNCUBE
        return burnCube;
        #else
        return desktop;
        #endif
    }

    // --- RATE_: on the clock. Turns per second unless noted. ---
    const float    RATE_TUMBLE               = 1.0f * RATE_SCALE; // Relative.
    const float    RATE_SPIN                 = 2.2f * RATE_SCALE; // Relative.
    const float    RATE_OCTAHEDRON_SPIN      = 1.1f * RATE_SCALE * burnCubePercent(125) / 100; // BurnCube at 125%.
    const float    RATE_SINE_WAVE            = 0.48f * RATE_SCALE; // Degrees per ms.
    const float    RATE_CYCLONE              = 0.60f * RATE_SCALE;
    const float RATE_TORNADO = (2.0f * RATE_SCALE) / SLOW_25;
    const float    RATE_HULA_COLOR           = burnCubePercent(150) / 100.0f; // Relative. BurnCube at 150%, colors too.
    const float RATE_HULA = (2.33f * RATE_SCALE) / SLOW_25 * RATE_HULA_COLOR;
    const float    RATE_GALAXY               = burnCubePercent(125) / 100.0f; // Relative. BurnCube at 125%.
    // Turns per minute, the same on both cubes to keep the wobble effect.
    const uint32_t RATE_WOBBLING_DISH        = 45;
    const float    RATE_LAVA_LAMP            = 1.0f * RATE_SCALE; // Relative. The card picks this or the slow one.
    const float    RATE_LAVA_LAMP_SLOW       = 0.3f * RATE_SCALE;
    // 175% on both cubes, colors too (from the desktop cube);
    // on the BurnCube 125% of that. Both relative.
    const float    RATE_DNA_SPIRAL_COLOR     = 1.75f * burnCubePercent(125) / 100;
    const float    RATE_DNA_SPIRAL           = 0.85f * RATE_SCALE * RATE_DNA_SPIRAL_COLOR;
    // Effect speeds, 0-255.
    const uint8_t  RATE_DRIFT_ROSE           = (uint8_t)(200 * RATE_SCALE);
    const uint8_t  RATE_PINWHEEL_ARMS        = (uint8_t)(32 * RATE_SCALE);
    const uint8_t  RATE_VECTOR_ARMS          = (uint8_t)(132 * RATE_SCALE);
    const uint8_t  RATE_BPM_CHECKERBOARD     = (uint8_t)(64 * RATE_SCALE);
    const uint8_t  RATE_CHUNCHUN             = (uint8_t)(128 * RATE_SCALE);

    // Paced by the clock, not by frames, at the speed they had per frame
    // (frame rates measured on the desktop cube; BurnCube worked out from them).
    const float    RATE_SADDLE               = 0.195f * RATE_SCALE;
    const float    RATE_SADDLE_FLEX          = 60.2f; // Lights per second, the same on both cubes.
    // Saddle's speed by turning axis (X, Y, Z), turning and flexing together.
    // BurnCube: Y at 125%, Z at 150%.
    const float    SADDLE_AXIS_SPEED[3]      = {1.0f, burnCubePercent(125) / 100.0f, burnCubePercent(150) / 100.0f};
    const float    RATE_MOVING_BOXES         = perCube(8.6f, 5.1f); // Lights per second.
    const float    RATE_RAIN                 = 26.3f * RATE_SCALE; // Lights per second.
    const float    RATE_RAIN_DROPS           = 45.3f; // New drops per second in light rain; medium 2x, heavy 3x.
    const float    RATE_RANDOM_FALL          = 47.7f * RATE_SCALE; // Lights per second; the return is twice this.
    const float    RATE_RANDOM_FALL_STARTS   = 477.0f; // Lights picked to let go, per second.

    // --- MOVE_MS_: on the clock. ---
    const uint32_t MOVE_MS_EXPAND            = (uint32_t)(50 * MOVE_TIME_SCALE); // Per half light of radius.
    // BurnCube at 125%; tumble unchanged.
    const uint32_t MOVE_MS_TETRAHEDRON_EXPAND = (uint32_t)(50 * MOVE_TIME_SCALE * 100 / burnCubePercent(125));
    const uint32_t MOVE_MS_SPRING            = (uint32_t)(50 * MOVE_TIME_SCALE); // Per light.
    // Per light at the wall's outer edge; HingeMotion adds one 60 Hz frame to
    // it, which is why frameWaitAt() works out the 125%.
    // BurnCube at 125%.
    const uint32_t MOVE_MS_HINGE_DANCE       = frameWaitAt(22 * MOVE_TIME_SCALE, burnCubePercent(125));
    // Relative: 50 is full speed, 100 half.
    const uint32_t MOVE_MS_HELIX             = (uint32_t)(50 * MOVE_TIME_SCALE);
    const uint32_t MOVE_MS_VERT_STREAMER     = (uint32_t)perCube(51, 76); // Per light the path travels down.

    // One whole light at a time, at the speed they had as a step per frame
    // (measured on the desktop cube except Bounce; BurnCube worked out from it).
    const uint32_t MOVE_MS_SPLAT             = (uint32_t)perCube(38, 57);
    const uint32_t MOVE_MS_BOUNCE            = (uint32_t)perCube(57, 76); // BurnCube at 125%.
    const uint32_t MOVE_MS_PIPES             = (uint32_t)perCube(32, 47);
    const uint32_t MOVE_MS_WILD_MOUSE        = (uint32_t)perCube(43, 68);
    const uint32_t MOVE_MS_FLYING_BOX        = (uint32_t)perCube(44, 69);
    // Julia moves on the clock; this only caps its frame rate.

    // --- FRAME_STEP_: change per frame. ---
    const uint8_t  FRAME_STEP_COLOR_TWINKLES = (uint8_t)(128 * RATE_SCALE); // Fade per frame, 0-255 effect speed.

    // --- Text and icons: one light per step, then the wait. ---
    #ifndef HARDWARE_BURNCUBE
        const uint32_t FRAME_WAIT_MS_TEXT_ICONS = 95;
        const uint16_t TEXT_CYCLES              = 2;
    #else
        const uint32_t FRAME_WAIT_MS_TEXT_ICONS = 150;
        // BurnCube: two passes of each message, about 31-51 s.
        const uint16_t TEXT_CYCLES              = 2;
    #endif

    enum MotionType { MOTION_STATIC=0, MOTION_EXPAND_COLLAPSE=1, MOTION_SPRING=2, MOTION_TUMBLING=3, MOTION_SPINNING=4 };

    #define MASK_STATIC          (1 << MOTION_STATIC)
    #define MASK_EXPAND_COLLAPSE (1 << MOTION_EXPAND_COLLAPSE)
    #define MASK_SPRING          (1 << MOTION_SPRING)
    #define MASK_TUMBLING        (1 << MOTION_TUMBLING)
    #define MASK_SPINNING        (1 << MOTION_SPINNING)

    #define MASK_SOLID           (1 << RENDER_SOLID)
    #define MASK_SHELL           (1 << RENDER_SHELL)
    #define MASK_WIREFRAME       (1 << RENDER_WIREFRAME)

   enum ConceptType {
        // Shapes
        CONCEPT_SHAPE_BOX = 0, CONCEPT_SHAPE_SPHERE = 1, CONCEPT_SHAPE_OVOID = 2, CONCEPT_SHAPE_TETRAHEDRON = 3,
        CONCEPT_SHAPE_OCTAHEDRON = 4, CONCEPT_SHAPE_MERKABA = 5, CONCEPT_SHAPE_TORUS = 6, CONCEPT_SHAPE_CYLINDER = 7,
        CONCEPT_SHAPE_HEMISPHERES = 8, CONCEPT_SHAPE_HOURGLASS = 9,
        // Scenes
        CONCEPT_SCENE_HINGE_DANCE = 10, CONCEPT_SCENE_SPLAT = 11, CONCEPT_SCENE_BOUNCE = 12, CONCEPT_SCENE_SADDLE = 13,
        CONCEPT_SCENE_SINE_WAVE = 14, CONCEPT_SCENE_RAIN = 15, CONCEPT_SCENE_CYCLONE = 16, CONCEPT_SCENE_VERT_STREAMER = 17,
        CONCEPT_SCENE_TORNADO = 18, CONCEPT_SCENE_HULA = 19, CONCEPT_SCENE_RANDOM_FALL = 20,
        CONCEPT_SCENE_PIPES, CONCEPT_SCENE_WILD_MOUSE, CONCEPT_SCENE_WOBBLING_DISH,
        CONCEPT_SCENE_HELIX, CONCEPT_SCENE_FLYING_BOX, CONCEPT_SCENE_MOVING_BOXES, CONCEPT_SCENE_ROLLING_BALL,
        CONCEPT_SCENE_DNA_SPIRAL, CONCEPT_SCENE_DRIFT_ROSE, CONCEPT_SCENE_COLOR_TWINKLES,
        CONCEPT_SCENE_VECTOR_ARMS, CONCEPT_SCENE_CHUNCHUN_SERP, CONCEPT_SCENE_CHUNCHUN_LISSAJOUS,
        CONCEPT_SCENE_BPM_CHECKERBOARD, CONCEPT_SCENE_BOUNCING_BALLS,
        // Text & Icons
        CONCEPT_SCENE_TEXT_FYB, CONCEPT_SCENE_ICONS_CCW, CONCEPT_SCENE_ICONS_CW, CONCEPT_SCENE_TEXT_PIZZA,
        CONCEPT_SCENE_TEXT_CUBINA, CONCEPT_SCENE_TEXT_YES, CONCEPT_SCENE_TEXT_YEAH, CONCEPT_SCENE_TEXT_ISRAEL,
        CONCEPT_SCENE_RUBIKS, CONCEPT_SCENE_TETRIS, CONCEPT_SCENE_JULIA, CONCEPT_SCENE_ATOMIC_ORBITS,
        CONCEPT_SCENE_TARTAN_OR_PASSING_PLANES,
        CONCEPT_SCENE_COMETS,
        CONCEPT_SCENE_PLANE_TRAILS,
        CONCEPT_SCENE_NOISE_CLOUDS, CONCEPT_SCENE_METEOR,
        CONCEPT_SCENE_SMASHING_PLANES,
        CONCEPT_SCENE_PS_IMPACT,
        CONCEPT_SCENE_PS_GHOST_RIDER,
        CONCEPT_SCENE_PS_BOX,
        CONCEPT_SCENE_ATOM_SMASHER, CONCEPT_SCENE_FIREWORKS,
        CONCEPT_SCENE_LAVA_LAMP,
        CONCEPT_SCENE_THE_MATRIX,
        CONCEPT_SCENE_PS_ATTRACTOR, CONCEPT_SCENE_PS_WATERFALL,
        CONCEPT_SCENE_PS_VOLCANO,
        CONCEPT_SCENE_PS_FIRE,
        CONCEPT_SCENE_PINWHEEL_ARMS,
        CONCEPT_SCENE_EYE_OF_SAURON,
        CONCEPT_SCENE_BLACKHOLE,
        CONCEPT_SCENE_PS_GALAXY,
        CONCEPT_SCENE_BOUNCING_BALL,
        CONCEPT_SCENE_PLASMA_ARMS,
        CONCEPT_SCENE_AURORA,
        CONCEPT_SCENE_PALETTE_AUDITION,
        CONCEPT_SCENE_PALETTE_REVIEW,
        CONCEPT_SCENE_FRACTAL_CAVERN, CONCEPT_SCENE_FRACTAL_SCULPTURE,
        CONCEPT_SCENE_RECURSIVE_CUBE,
        CONCEPT_SCENE_FIBONACCI,
        CONCEPT_SCENE_COPRIME_WEAVE, CONCEPT_SCENE_PRIME_SYMMETRY,
        CONCEPT_SCENE_BRUSH_XOR, CONCEPT_SCENE_BRUSH_VORONOI, CONCEPT_SCENE_KALEIDOSCOPE,
        CONCEPT_SCENE_FLOATING_RINGS,
        CONCEPT_SCENE_SHAPE_MORPH,
        CONCEPT_SCENE_SPRING_SCULPTURE,
        CONCEPT_SCENE_VAPOR_BURST,
        CONCEPT_SCENE_WAVING_CELL_DEEP, // Trial.
        CONCEPT_COUNT
    };

    static const int NUM_SHAPES = 10;
    static const int TOTAL_CONCEPTS = CONCEPT_COUNT;

    // Ordered playback defaults to reading this list from the bottom up.
    // Concept IDs still index the rule and name tables and the shuffled deck.
    constexpr ConceptType orderedConcepts[] = {
        // Switched off
        CONCEPT_SCENE_METEOR,
        CONCEPT_SCENE_NOISE_CLOUDS,
        CONCEPT_SCENE_TEXT_ISRAEL,
        CONCEPT_SCENE_ICONS_CCW,
        CONCEPT_SHAPE_TORUS,
        CONCEPT_SHAPE_OVOID,
        // Marquee
        CONCEPT_SCENE_TEXT_FYB,
        CONCEPT_SCENE_ICONS_CW,
        CONCEPT_SCENE_TEXT_PIZZA,
        CONCEPT_SCENE_TEXT_CUBINA,
        CONCEPT_SCENE_TEXT_YES,
        CONCEPT_SCENE_TEXT_YEAH,
        // Games
        CONCEPT_SCENE_RUBIKS,
        CONCEPT_SCENE_TETRIS,
        // Eye of Sauron
        CONCEPT_SCENE_EYE_OF_SAURON,
        // Flows
        CONCEPT_SCENE_PS_VOLCANO,
        CONCEPT_SCENE_PS_WATERFALL,
        CONCEPT_SCENE_PS_FIRE,
        // Patterns
        CONCEPT_SCENE_THE_MATRIX,
        CONCEPT_SCENE_BPM_CHECKERBOARD,
        CONCEPT_SCENE_RANDOM_FALL,
        CONCEPT_SCENE_RAIN,
        CONCEPT_SCENE_COLOR_TWINKLES,
        // Balls
        CONCEPT_SCENE_LAVA_LAMP,
        CONCEPT_SCENE_BOUNCING_BALL,
        CONCEPT_SCENE_PS_BOX,
        CONCEPT_SCENE_BOUNCING_BALLS,
        CONCEPT_SCENE_ROLLING_BALL,
        // Boxes
        CONCEPT_SCENE_MOVING_BOXES,
        CONCEPT_SCENE_BRUSH_XOR,
        CONCEPT_SCENE_KALEIDOSCOPE, // Descending: Voronoi, Kaleidoscope, XOR.
        CONCEPT_SCENE_BRUSH_VORONOI,
        CONCEPT_SCENE_FLYING_BOX,
        // Explosions
        CONCEPT_SCENE_VAPOR_BURST, // Descending: after PS Impact.
        CONCEPT_SCENE_PS_IMPACT,
        CONCEPT_SCENE_FIREWORKS,
        CONCEPT_SCENE_ATOM_SMASHER,
        // Swirls
        CONCEPT_SCENE_PINWHEEL_ARMS,
        CONCEPT_SCENE_PRIME_SYMMETRY,
        CONCEPT_SCENE_COPRIME_WEAVE,
        CONCEPT_SCENE_ATOMIC_ORBITS,
        CONCEPT_SCENE_TORNADO,
        CONCEPT_SCENE_CYCLONE,
        CONCEPT_SCENE_PS_ATTRACTOR,
        CONCEPT_SCENE_BLACKHOLE,
        CONCEPT_SCENE_PS_GALAXY,
        // Streamers
        CONCEPT_SCENE_PLASMA_ARMS,
        CONCEPT_SCENE_VECTOR_ARMS,
        CONCEPT_SCENE_DRIFT_ROSE,
        CONCEPT_SCENE_COMETS,
        CONCEPT_SCENE_WILD_MOUSE,
        CONCEPT_SCENE_RECURSIVE_CUBE,
        CONCEPT_SCENE_PIPES,
        CONCEPT_SCENE_FLOATING_RINGS, // Descending: immediately after Hula.
        CONCEPT_SCENE_HULA,
        CONCEPT_SCENE_PS_GHOST_RIDER,
        CONCEPT_SCENE_CHUNCHUN_SERP,
        CONCEPT_SCENE_CHUNCHUN_LISSAJOUS,
        CONCEPT_SCENE_FIBONACCI, // After DNA Spiral in descending playback.
        CONCEPT_SCENE_DNA_SPIRAL,
        CONCEPT_SCENE_HELIX,
        CONCEPT_SCENE_VERT_STREAMER,
        // Surfaces
        CONCEPT_SCENE_AURORA,
        CONCEPT_SCENE_WOBBLING_DISH,
        CONCEPT_SCENE_FRACTAL_CAVERN,
        CONCEPT_SCENE_JULIA,
        CONCEPT_SCENE_SINE_WAVE,
        CONCEPT_SCENE_SADDLE,
        // Planes
        CONCEPT_SCENE_TARTAN_OR_PASSING_PLANES,
        CONCEPT_SCENE_PLANE_TRAILS,
        CONCEPT_SCENE_SMASHING_PLANES,
        CONCEPT_SCENE_BOUNCE,
        CONCEPT_SCENE_SPLAT,
        CONCEPT_SCENE_HINGE_DANCE,
        CONCEPT_SCENE_SHAPE_MORPH, // Descending: immediately after the Shapes group.
        // Shapes
        CONCEPT_SHAPE_HOURGLASS,
        CONCEPT_SHAPE_HEMISPHERES,
        CONCEPT_SHAPE_CYLINDER,
        CONCEPT_SHAPE_MERKABA,
        CONCEPT_SHAPE_OCTAHEDRON,
        CONCEPT_SHAPE_TETRAHEDRON,
        CONCEPT_SHAPE_SPHERE,
        CONCEPT_SCENE_WAVING_CELL_DEEP, // Descending: right after Box, whose last paint is Waving Cell (trial).
        CONCEPT_SHAPE_BOX,
        CONCEPT_SCENE_PALETTE_AUDITION,
        CONCEPT_SCENE_SPRING_SCULPTURE, // Retained, disabled.
        // Off.
        CONCEPT_SCENE_FRACTAL_SCULPTURE,
        // Head of the deck: when enabled, the Current
        // Automated Palette Review must play first. Keep it last here, since
        // descending play starts from the end.
        CONCEPT_SCENE_PALETTE_REVIEW,
    };
    static_assert(sizeof(orderedConcepts) / sizeof(orderedConcepts[0]) == TOTAL_CONCEPTS,
                  "Ordered deck must contain every concept");

    constexpr bool lissajousCard(uint8_t concept) {
        return concept == CONCEPT_SCENE_CHUNCHUN_LISSAJOUS;
    }
    // Words and icons: a deck of their own in random play.
    constexpr bool billboardCard(uint8_t concept) {
        return concept >= CONCEPT_SCENE_TEXT_FYB && concept <= CONCEPT_SCENE_TEXT_ISRAEL;
    }
    // Watch cards: they stay until Next even when the deck advances by itself.
    constexpr bool cardWaitsForNext(uint8_t concept) {
        return concept == CONCEPT_SCENE_PALETTE_AUDITION || concept == CONCEPT_SCENE_PALETTE_REVIEW;
    }

    struct ShapeRule { bool enabled; uint8_t demoBoost; uint16_t allowedMotions; uint8_t allowedRenders; };
    struct SceneRule { bool enabled; uint8_t demoBoost; };

    // One shuffled Box slot for each texture in its full-volume rotation.
    constexpr ShaderMode boxShaders[] = {MODE_UNIFORM_CYCLE, MODE_LINEAR_FLOW,
        MODE_NOISE_FIELD, MODE_SCATTER, MODE_DISTANCE_FIELD, MODE_HIPHOTIC,
        MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL};
    constexpr uint8_t boxShaderCount = sizeof(boxShaders) / sizeof(boxShaders[0]);

    const ShapeRule SHAPE_RULES[] = {
        /* Box         */ { true,  boxShaderCount, MASK_STATIC, MASK_SOLID },
        /* Sphere      */ { true,  1, MASK_STATIC | MASK_EXPAND_COLLAPSE, MASK_SOLID  },
        /* Ovoid       */ { false, 1, MASK_STATIC | MASK_EXPAND_COLLAPSE | MASK_TUMBLING, MASK_SOLID  },
        /* Tetrahedron */ { true, 1, MASK_EXPAND_COLLAPSE | MASK_TUMBLING, MASK_SOLID | MASK_WIREFRAME },
        /* Octahedron  */ { true, 1, MASK_SPINNING, MASK_SOLID },
        /* Merkaba     */ { true,  2, MASK_TUMBLING, MASK_SOLID },
        /* Torus       */ { false, 1, MASK_TUMBLING | MASK_SPINNING, MASK_SOLID },
        /* Cylinder    */ { true,  1, MASK_TUMBLING, MASK_SOLID },
        /* Hemispheres */ { true, 1, MASK_EXPAND_COLLAPSE | MASK_TUMBLING, MASK_SOLID },
        /* Hourglass   */ { true,  1, MASK_TUMBLING, MASK_SOLID }
    };

#ifdef HARDWARE_BURNCUBE
    constexpr bool onBurnCube = true;
#else
    constexpr bool onBurnCube = false;
#endif

    // Julia 3D plays on the desktop cube only.
    const SceneRule SCENE_RULES[] = {
        /* Hinge Dance  */ { true,  1 }, /* Plane Splat  */ { true,  2 }, /* Plane Bounce */ { true,  2 },
        /* Saddle       */ { true,  1 }, /* Sine Wave    */ { true,  2 }, /* Rain         */ { true,  1 },
        /* Cyclone      */ { true,  2 }, /* Vert Stream  */ { true,  1 }, /* Tornado      */ { true,  1 },
        /* Hula         */ { true,  1 }, /* Random Fall  */ { true,  1 },
        /* Vert Pipes   */ { true,  1 }, /* Wild Mouse   */ { true,  1 },
        /* Wobbling Dish*/ { true,  1 }, /* Helix        */ { true,  1 }, /* Flying Boxes */ { true,  2 },
        /* Moving Boxes */ { true,  2 }, /* Rolling Ball */ { true,  1 },
        /* DNA Spiral   */ { true,  1 }, /* Drift Rose   */ { true,  1 }, /* Twinkles */     { true,  1 }, /* Vector Arms  */ { true,  1 },
        /* Chunchun S   */ { true,  1 }, /* Chunchun L   */ { true,  1 }, /* BPM Checker  */ { true,  1 }, /* Bounce Ballsz*/ { true,  1 },
        /* Text FYB     */ { true,  1 }, /* Icons CCW    */ { false,  1 }, /* Icons CW     */ { true,  2},
        /* Text Pizza   */ { true,  1 }, /* Text Cubina  */ { true,  1 }, /* Text Just Y. */ { true,  1 },
        /* Text F Yeah  */ { true,  1 }, /* Text Israel  */ { false, 1 }, /* Rubiks       */ { true,  1 },
        /* Tetris       */ { true,  1 }, /* Julia */ { true && !onBurnCube, 1 }, /* Atomic Orbits */ { true, 1 },
        /* Tartan / Passing Planes */ { true, 1 },
        /* Comets */ { true, 1 },
        /* Plane Trails */ { true, 1 },
        /* Noise Clouds */ { false, 1 }, /* Meteor 3D */ { false, 1 },
        /* Smashing Planes */ { true, 1 }, /* PS Impact */ { true, 1 },
        /* PS Ghost Rider */ { true, 1 },
        /* PS Box */ { true, 1 },
        /* Atom Smasher */ { true, 1 }, /* Fireworks */ { true, 1 },
        /* Lava Lamp */ { true, 2 },
        /* The Matrix */ { true, 1 },
        /* PS Attractor */ { true, 1 }, /* PS Waterfall */ { true, 1 },
        /* PS Volcano */ { true, 1 }, /* PS Fire */ { true, 1 },
        /* Growing Pinwheel */ { true, 1 },
        /* Eye of Sauron */ { true, 1 },
        /* Black Hole */ { true, 1 },
        /* PS Galaxy */ { true, 1 },
        /* Bouncing Ball */ { true, 1 },
        /* Plasma Arms */ { true, 1 },
        /* Aurora */ { true, 1 },
        /* Palette Audition */ { false, 0 }, // Enable for a palette review.
        /* Current Automated Palette Review */ { false, 1 }, // Watch only: every allowed palette x shader, 3 s each.
        /* Fractal Cavern */ { true, 1 },
        /* Fractal Sculpture */ { false, 1 }, // Rejected bulb; preserve for comparison only.
        /* Waffles */ { true, 1 },
        /* Fibonacci */ { true, 1 },
        /* Ribbons */ { true, 1 },
        /* Pinwheel Arms */ { true, 1 },
        /* XOR */ { true, 1 }, /* Voronoi */ { true, 1 }, /* Kaleidoscope */ { true, 1 },
        /* Floating Rings */ { true, 1 },
        /* Shape Morph */ { true, 1 },
        /* Spring Sculpture */ { false, 1 }, // Off.
        /* Scatter-Gather */ { true, 1 },
        /* Waving Cell Deep */ { true, 1 }, // Trial.
    };

    static const char* sceneNames[] = {
        "Box", "Sphere", "Ovoid", "Tetrahedron", "Octahedron", "Merkaba", "Torus", "Cylinder", "Hemispheres", "Cones",
        "Hinge Dance", "Splat", "Bounce", "Saddle", "Sine Wave", "Rain", "Cyclone", "Vert Streamer", "Tornado", "Hula", 
        "Random Fall", "Pipes", "Wild Mouse", "Wobbling Dish", "What The Helix",
        "Flying Boxes", "Moving Boxes", "Rolling Ball", "DNA", "Drift Rose 3D",
        "Color Twinkles", "Vector Arms", "Birds", "Pretzel", "Breathing", "Bouncing Balls",
        "Text: FYB", "Icons: CCW", "Icons: CW", "Text: Pizza", "Text: Cubina", "Text: Just Yes", "Text: F Yeah", "Text: Israel", 
        "Rubiks Cube", "Tetris", "Julia 3D", "Atomic Orbits",
        "Tartan / Passing Planes",
        "Comets", "Plane Trails",
        "Noise Clouds", "Meteor 3D",
        "Smashing Planes", "PS Impact",
        "PS Ghost Rider", "PS Box",
        "Atom Smasher", "Fireworks",
        "Lava Lamp",
        "The Matrix",
        "PS Attractor", "PS Waterfall",
        "PS Volcano", "PS Fire", "Growing Pinwheel",
        "Eye of Sauron", "Black Hole", "PS Galaxy", "Bouncing Ball",
        "Plasma Arms", "Aurora", "Palette Audition", "Current Automated Palette Review", "Fractal Cavern", "Fractal Sculpture",
        "Waffles", "Fibonacci", "Ribbons", "Pinwheel Arms",
        "Lattice", "Voronoi", "Kaleidoscope", "Floating Rings", "Shape Morph", "Spring Sculpture", "Scatter-Gather",
        "Waving Cell Deep"
    };

    static_assert(sizeof(SCENE_RULES) / sizeof(SCENE_RULES[0]) == TOTAL_CONCEPTS - NUM_SHAPES,
                  "Scene rules must match the concept deck");
    static_assert(sizeof(sceneNames) / sizeof(sceneNames[0]) == TOTAL_CONCEPTS,
                  "Scene names must match the concept deck");

    static const char* renderNames[] = {"Solid", "Shell", "Wireframe"};
    static const char* motionNames[] = {"Static", "Expand/Collapse", "Spring", "Tumbling", "Spinning"};

    template <typename T>
    static uint8_t popLowestBit(T& currentMask, T validMask) {
        if (currentMask == 0) currentMask = validMask; 
        if (currentMask == 0) return 0; 
        for (int i = 0; i < sizeof(T) * 8; i++) {
            if (currentMask & (1 << i)) {
                currentMask &= ~(1 << i); return i; 
            }
        }
        return 0; 
    }

    struct ConceptDebugState {
        uint16_t motionMask = 0; 
    };

    // --- Static Engine State Variables ---
    uint8_t artDeck[256]; 
    int artIndex = 999; 
    int artDeckSize = 0;
    
    uint8_t billboardDeck[256]; 
    int billboardIndex = 999; 
    int billboardDeckSize = 0;
    
    bool decksBuilt = false;
    bool playingArt = true;
    
    int currentArtRep = 0;
    int currentBillboardRep = 0;
    
    int seqIndex = -1; // Initialized from the selected ordered direction.
    ConceptDebugState states[TOTAL_CONCEPTS]; 
    uint8_t orderedBoxStep = 0;
#if INCLUDE_CURATED_PALETTES
    size_t paletteAuditionIndex = 0;
#endif
    uint8_t shuffledBoxStep = 0;

    // Only playback state lives here. Rendering, durations and weighted normal
    // deck membership below remain unchanged. Audio has a separate index bag.
    bool animationSceneActive = false;
    bool animationSceneOrdered = false;

#if CUBINA_WEB_REMOTE
    // Phone remote: the cards played, like a browser's history. One entry per
    // card: its motions and Box textures are versions that
    // Remix steps through, not extra Next presses. An entry holds the deck
    // state from before the card consumed its version, and the random seed, so
    // going back shows the same version with the same opening choices.
    // The shader and color chosen with the page's arrows (-1 = as rolled).
    // Colors: a palette ID, kRemoteSolid + n, or kRemotePair + n.
    struct RemoteLook {
        int8_t shader;
        int16_t color;
    };
    constexpr int16_t kRemoteSolid = 300, kRemotePair = 400;
    constexpr RemoteLook kRemoteNoLook = {-1, -1};
    struct RemoteCardState {
        int16_t seqIndex;
        uint8_t boxStep;
        uint16_t motionMask;
        uint16_t seed;
        int8_t picks[WebRemote::kVariantLines];
        RemoteLook look;
    };
    constexpr uint8_t kRemoteHistory = 32;
    RemoteCardState remoteHistory[kRemoteHistory]; // oldest first
    uint8_t remoteCount = 0, remoteCursor = 0;
    enum class RemoteStart : uint8_t { NewCard, Replay, NewVersion, Picked };
    RemoteStart remoteStart = RemoteStart::NewCard;
    RemoteLook remoteLook = kRemoteNoLook;
    // Versions the owner tapped for the card now playing (-1 = roll as usual).
    int8_t remotePicks[WebRemote::kVariantLines] = {-1, -1, -1};

    // A roll the deck makes itself: the tapped version wins.
    uint8_t remoteRoll(uint8_t line, uint8_t sides, uint8_t rolled) {
        return remotePicks[line] >= 0 && remotePicks[line] < sides ? uint8_t(remotePicks[line]) : rolled;
    }

    // The tuning constant behind each card's speed (the native unit the
    // page shows). Empty: the card keeps its own time.
    const char *speedConstantName(uint8_t concept, uint8_t motion) {
        if (concept < NUM_SHAPES) {
            switch (motion) {
                case MOTION_STATIC: return "";
                case MOTION_EXPAND_COLLAPSE: return concept == CONCEPT_SHAPE_TETRAHEDRON ?
                    "MOVE_MS_TETRAHEDRON_EXPAND" : "MOVE_MS_EXPAND";
                case MOTION_SPRING: return "MOVE_MS_SPRING";
                case MOTION_TUMBLING: return "RATE_TUMBLE";
                default: return concept == CONCEPT_SHAPE_OCTAHEDRON ?
                    "RATE_OCTAHEDRON_SPIN" : "RATE_SPIN";
            }
        }
        switch (concept) {
#define REMOTE_SPEED(kind, c) case CONCEPT_SCENE_##c: return #kind "_" #c;
            REMOTE_SPEED(RATE, SINE_WAVE) REMOTE_SPEED(RATE, CYCLONE) REMOTE_SPEED(RATE, TORNADO)
            REMOTE_SPEED(RATE, HULA) REMOTE_SPEED(RATE, WOBBLING_DISH) REMOTE_SPEED(RATE, LAVA_LAMP)
            REMOTE_SPEED(RATE, DNA_SPIRAL) REMOTE_SPEED(RATE, DRIFT_ROSE) REMOTE_SPEED(RATE, VECTOR_ARMS)
            REMOTE_SPEED(RATE, BPM_CHECKERBOARD) REMOTE_SPEED(RATE, PINWHEEL_ARMS)
            REMOTE_SPEED(MOVE_MS, HINGE_DANCE) REMOTE_SPEED(MOVE_MS, HELIX)
            REMOTE_SPEED(MOVE_MS, SPLAT) REMOTE_SPEED(MOVE_MS, BOUNCE) REMOTE_SPEED(MOVE_MS, VERT_STREAMER)
            REMOTE_SPEED(MOVE_MS, PIPES) REMOTE_SPEED(MOVE_MS, WILD_MOUSE) REMOTE_SPEED(MOVE_MS, FLYING_BOX)
            REMOTE_SPEED(RATE, MOVING_BOXES)
            REMOTE_SPEED(RATE, SADDLE) REMOTE_SPEED(RATE, RAIN) REMOTE_SPEED(RATE, RANDOM_FALL)
            REMOTE_SPEED(FRAME_STEP, COLOR_TWINKLES)
            REMOTE_SPEED(FRAME_MS, JULIA)
#undef REMOTE_SPEED
            case CONCEPT_SCENE_CHUNCHUN_SERP:
            case CONCEPT_SCENE_CHUNCHUN_LISSAJOUS: return "RATE_CHUNCHUN";
            default:
                if (concept >= CONCEPT_SCENE_TEXT_FYB && concept <= CONCEPT_SCENE_TEXT_ISRAEL)
                    return "FRAME_WAIT_MS_TEXT_ICONS";
                return "";
        }
    }

    const char *remoteMotionName(uint8_t motion) {
        static const char *names[] = {"Still", "Growing and shrinking", "Springing", "Tumbling", "Spinning"};
        return names[motion];
    }

    // Full names for the page; abbreviations in sceneNames are spelled out.
    void remoteCardName(char *out, size_t size, uint8_t concept, uint8_t motion,
                        RenderMode rMode, ShaderMode shader, const char *sceneName) {
        if (concept == CONCEPT_SHAPE_BOX) {
            snprintf(out, size, "Box · %s", PaletteUtils::shaderName(shader));
            return;
        }
        if (concept < NUM_SHAPES) {
            snprintf(out, size, "%s · %s%s", sceneNames[concept], remoteMotionName(motion),
                     rMode == RENDER_WIREFRAME ? " · Wireframe" : "");
            return;
        }
        const char *name = sceneName;
        switch (concept) {
            case CONCEPT_SCENE_SPLAT: name = "Plane Splat"; break;
            case CONCEPT_SCENE_BOUNCE: name = "Plane Bounce"; break;
            case CONCEPT_SCENE_VERT_STREAMER: name = "Vertical Streamer"; break;
            case CONCEPT_SCENE_ICONS_CW: name = "Icons · Clockwise"; break;
            case CONCEPT_SCENE_ICONS_CCW: name = "Icons · Counterclockwise"; break;
            default: break;
        }
        snprintf(out, size, "%s", name);
    }

    // The next random8(sides) an effect will make, without using it up: for
    // effects whose own roll stays untouched. Only valid just before the call.
    uint8_t remotePeekRoll(uint8_t sides, bool afterColorRoll = false) {
        const uint16_t seed = random16_get_seed();
        if (afterColorRoll) (void)PaletteUtils::getRandomVibrantColor();
        const uint8_t roll = random8(sides);
        random16_set_seed(seed);
        return roll;
    }

    // Move the generator along until that roll will come out as `want`.
    void remoteForceRoll(uint8_t sides, uint8_t want) {
        for (int tries = 0; tries < 1000 && remotePeekRoll(sides) != want; ++tries) random8();
    }

    // The same for a roll made inside an effect: when a version was tapped,
    // move the generator along until that roll will come out as asked.
    uint8_t remoteEffectRoll(uint8_t line, uint8_t sides, bool afterColorRoll = false) {
        uint8_t roll = remotePeekRoll(sides, afterColorRoll);
        for (int tries = 0; tries < 1000 && roll != remoteRoll(line, sides, roll); ++tries) {
            random8();
            roll = remotePeekRoll(sides, afterColorRoll);
        }
        return roll;
    }

    // The shape versions: motions and Box textures the deck steps through,
    // and the die rolls (filled/wireframe, tetrahedron treatment).
    void remoteShapeVariants(uint8_t concept, uint8_t motion, RenderMode rMode,
                             ShaderMode shader, const CRGBPalette16 &pal) {
        char list[144] = "";
        int selected = -1, count = 0;
        const auto add = [&](const char *name, bool playing) {
            const size_t used = strlen(list);
            snprintf(list + used, sizeof(list) - used, "%s%s", count ? "|" : "", name);
            if (playing) selected = count;
            ++count;
        };
        if (concept == CONCEPT_SHAPE_BOX) {
            for (uint8_t i = 0; i < boxShaderCount; ++i)
                add(PaletteUtils::shaderName(boxShaders[i]), boxShaders[i] == shader);
            WebRemote::publishVariant(0, "Textures", list, selected);
            return;
        }
        for (uint8_t i = 0; i <= MOTION_SPINNING; ++i)
            if (SHAPE_RULES[concept].allowedMotions & (1 << i)) add(remoteMotionName(i), i == motion);
        if (count > 1) WebRemote::publishVariant(0, "Motions", list, selected);
        if (concept != CONCEPT_SHAPE_TETRAHEDRON || motion != MOTION_EXPAND_COLLAPSE) return;
        WebRemote::publishVariant(1, "Drawn as", "Filled 50%|Wireframe 50%", rMode == RENDER_WIREFRAME ? 1 : 0);
        // Shapes.h rolls the treatment itself and stays untouched. It first
        // draws a vibrant color when the palette is the white/gray marker.
        const bool colorRoll = (shader == MODE_SOLID || shader == MODE_SPATIAL_GRADIENT) &&
            (pal[0] == CRGB(CRGB::White) || pal[0] == CRGB(CRGB::Gray));
        const uint8_t treatment = remoteEffectRoll(2, 3, colorRoll);
        WebRemote::publishVariant(2, "Version",
            "Classic 33%|Companions 33%|Alternating four/eight corners 33%", treatment);
    }

    // ---- The shader and color arrows ----
    // Only for cards that draw everything with the one shader and palette the
    // deck hands them. Cards that color each object themselves (Vertical
    // Streamer's four streams included) or have a fixed design get no arrows.
    struct RemoteShown {
        uint8_t concept, motion;
        RenderMode rMode;
        ShaderMode shader;
        int16_t color;
    };
    RemoteShown remoteShown = {0, 0, RENDER_SOLID, MODE_SOLID, -1};
    CRGBPalette16 remoteStrip;  // the colors now playing, for the page
    constexpr uint8_t kRemoteMaxColors = 64;

    const struct {
        const char *name;
        CRGB color;
    } kRemoteSolids[] = {
        {"Red", CRGB(255, 0, 0)},      {"Orange", CRGB(255, 128, 0)}, {"Yellow", CRGB(255, 255, 0)},
        {"Green", CRGB(0, 255, 0)},    {"Blue", CRGB(0, 0, 255)},     {"Indigo", CRGB(75, 0, 255)},
        {"Violet", CRGB(180, 0, 255)},
    };

    // Shapes drawn in a pair of colors that GeometryEngine picks apart.
    bool remotePairCard(uint8_t concept) {
        return concept == CONCEPT_SHAPE_OCTAHEDRON || concept == CONCEPT_SHAPE_MERKABA ||
               concept == CONCEPT_SHAPE_CYLINDER || concept == CONCEPT_SHAPE_HEMISPHERES ||
               concept == CONCEPT_SHAPE_HOURGLASS;
    }

    bool remotePaletteOnlyCard(uint8_t concept) {
        return concept == CONCEPT_SCENE_TORNADO || concept == CONCEPT_SCENE_HULA ||
               concept == CONCEPT_SCENE_CHUNCHUN_SERP || lissajousCard(concept) ||
               concept == CONCEPT_SCENE_BPM_CHECKERBOARD || concept == CONCEPT_SCENE_BOUNCING_BALLS ||
               concept == CONCEPT_SCENE_LAVA_LAMP;
    }

    // Effects that roll one shader and palette themselves (remotePlan).
    bool remoteOwnPlanCard(uint8_t concept) {
        return concept == CONCEPT_SCENE_WOBBLING_DISH || concept == CONCEPT_SCENE_HELIX;
    }

    // Cards that give each object its own look, listed on the page.
    const char *remotePartsLabel(uint8_t concept) {
        switch (concept) {
            case CONCEPT_SCENE_VERT_STREAMER: return "Streams";
            case CONCEPT_SCENE_MOVING_BOXES: return "Boxes";
            case CONCEPT_SCENE_BOUNCING_BALL: return "Balls";
            case CONCEPT_SCENE_WILD_MOUSE: return "Mice";
            case CONCEPT_SCENE_SMASHING_PLANES:
            case CONCEPT_SCENE_BOUNCE: return "Planes";
            default: return nullptr;
        }
    }

    // Cards that use one look at a time and roll a new one every move.
    bool remoteOneLookAtATime(uint8_t concept) {
        return concept == CONCEPT_SCENE_HINGE_DANCE || concept == CONCEPT_SCENE_SPLAT ||
               concept == CONCEPT_SCENE_FLYING_BOX;
    }

    // What the page says where the serial log says "Internal". The effect's
    // own report (remoteLogged, remotePlan) then fills in the live ones.
    void remoteDescribe(uint8_t concept, const char *&shader, const char *&color, const char *&detail) {
        if (remotePartsLabel(concept)) {
            shader = concept == CONCEPT_SCENE_WILD_MOUSE ? "Linear Flow" : "Each object picks its own";
            color = concept == CONCEPT_SCENE_WILD_MOUSE ? "Each mouse picks its own, listed below" : "Listed below";
            return;
        }
        if (remoteOneLookAtATime(concept)) {
            shader = color = "Choosing"; // remoteLogged fills these in at each move.
            detail = "Picks a new look every move";
            return;
        }
        if (remotePaletteOnlyCard(concept) && concept != CONCEPT_SCENE_BOUNCING_BALLS)
            shader = "Fixed: the palette moves with the shape";
        if (!strcmp(shader, "Internal")) shader = "Fixed design";
        switch (concept) {
            case CONCEPT_SCENE_SHAPE_MORPH: color = "Choosing"; break; // remoteLogged
            case CONCEPT_SCENE_FIREWORKS:
                shader = "Each burst picks its own";
                color = "Solid, palette or rainbow";
                break;
            case CONCEPT_SCENE_TEXT_FYB:
            case CONCEPT_SCENE_TEXT_YEAH: color = "Yellow letters / Lava background"; break;
            case CONCEPT_SCENE_TEXT_PIZZA:
            case CONCEPT_SCENE_TEXT_CUBINA: color = "Gold letters / Ocean background"; break;
            case CONCEPT_SCENE_TEXT_YES: color = "White letters / Forest background"; break;
            case CONCEPT_SCENE_TEXT_ISRAEL: color = "White letters / Ocean background"; break;
            case CONCEPT_SCENE_ICONS_CW:
            case CONCEPT_SCENE_ICONS_CCW: color = "Each icon's own colors"; break;
            case CONCEPT_SCENE_RUBIKS: color = "Cube face colors"; break;
            case CONCEPT_SCENE_TETRIS: color = "Piece colors"; break;
            default:
                if (!strcmp(color, "Per-object choices follow")) color = "Fixed design";
                break;
        }
    }

    // Cards whose Uniform Cycle is always a Rainbow cycle.
    bool remoteRainbowCycle(uint8_t concept) {
        return concept < NUM_SHAPES || concept == CONCEPT_SCENE_SINE_WAVE;
    }

    // The shaders the deck itself may roll for this card.
    uint8_t remoteShaders(uint8_t concept, uint8_t motion, RenderMode rMode, ShaderMode *out) {
        uint8_t count = 0;
        const bool box = concept == CONCEPT_SHAPE_BOX;
        const bool still = concept < NUM_SHAPES && motion == MOTION_STATIC;
        if (box || concept == CONCEPT_SHAPE_SPHERE || concept == CONCEPT_SHAPE_TETRAHEDRON) {
            if (box || still) {
                for (ShaderMode mode : boxShaders) out[count++] = mode;
                return count;
            }
        } else if (concept == CONCEPT_SCENE_RAIN || concept == CONCEPT_SCENE_CYCLONE) {
            for (ShaderMode mode : {MODE_SOLID, MODE_UNIFORM_CYCLE, MODE_LINEAR_FLOW, MODE_NOISE_FIELD, MODE_SCATTER,
                                    MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL})
                out[count++] = mode;
            return count;
        } else if (concept != CONCEPT_SCENE_SADDLE && concept != CONCEPT_SCENE_SINE_WAVE &&
                   concept != CONCEPT_SCENE_ROLLING_BALL && !remoteOwnPlanCard(concept)) return 0;
        for (uint8_t mode = rMode == RENDER_WIREFRAME || concept == CONCEPT_SCENE_HELIX ? MODE_UNIFORM_CYCLE
                                                                                        : MODE_SOLID;
             mode < SHADER_MODE_COUNT; ++mode)
            out[count++] = ShaderMode(mode);
        return count;
    }

    // The colors to step through with this shader, under the card's own rules:
    // the owner's per-shader block lists, and dark palettes only on Box.
    uint8_t remoteColors(uint8_t concept, ShaderMode shader, int16_t *out) {
        uint8_t count = 0;
        if (remotePairCard(concept)) {
            uint8_t pairs;
            PaletteUtils::shapeColorPairs(pairs);
            for (uint8_t i = 0; i < pairs; ++i) out[count++] = kRemotePair + i;
            if (concept == CONCEPT_SHAPE_MERKABA) out[count++] = kRemotePair + pairs; // Its four colors.
            return count;
        }
        if (concept == CONCEPT_SCENE_BRUSH_XOR) {
            out[0] = 6;
            out[1] = 11;
            return 2;
        }
        ShaderMode modes[SHADER_MODE_COUNT];
        if (remotePaletteOnlyCard(concept)) shader = MODE_LINEAR_FLOW; // Blocks nothing.
        else if (!remoteShaders(concept, MOTION_STATIC, RENDER_SOLID, modes)) return 0;
        const bool fullPool = concept == CONCEPT_SCENE_SADDLE || concept == CONCEPT_SCENE_SINE_WAVE ||
                              remoteOwnPlanCard(concept);
        if (shader == MODE_HIPHOTIC || (shader == MODE_UNIFORM_CYCLE && remoteRainbowCycle(concept))) return 0;
        if (shader == MODE_WAVING_CELL) {
            out[0] = 6;
            out[1] = 11;
            return 2;
        }
        if (shader == MODE_SOLID || (shader == MODE_SPATIAL_GRADIENT && !fullPool)) {
            for (uint8_t i = 0; i < sizeof(kRemoteSolids) / sizeof(kRemoteSolids[0]); ++i)
                out[count++] = kRemoteSolid + i;
            return count;
        }
#if INCLUDE_CURATED_PALETTES
        static_assert(CuratedPalettes::count <= kRemoteMaxColors, "Room for every palette");
        for (const auto &entry : CuratedPalettes::entries) {
            if (entry.isDarkPalette && concept != CONCEPT_SHAPE_BOX) continue;
            if (!PaletteUtils::paletteBlockedFor(shader, entry.id)) out[count++] = entry.id;
        }
#endif
        return count;
    }

    template <typename T, typename V>
    int remoteIndexOf(const T *list, uint8_t count, V value) {
        for (uint8_t i = 0; i < count; ++i)
            if (int(list[i]) == int(value)) return i;
        return -1;
    }

    CRGBPalette16 remoteLoadColor(int16_t color) {
        if (color >= kRemotePair) {
            uint8_t pairs;
            PaletteUtils::shapeColorPairs(pairs);
            return CRGBPalette16(color == kRemotePair + pairs ? CRGB(CRGB::White) : CRGB(CRGB::Gray));
        }
        if (color >= kRemoteSolid) {
            const auto &solid = kRemoteSolids[color - kRemoteSolid];
            PaletteUtils::describeSolid(solid.color);
            snprintf(PaletteUtils::getPaletteNameBuffer(), 64, "Solid %s", solid.name);
            return CRGBPalette16(solid.color);
        }
#if INCLUDE_CURATED_PALETTES
        for (const auto &entry : CuratedPalettes::entries) {
            if (entry.id != color) continue;
            PaletteUtils::describePalette(entry.name, entry.id);
            return CuratedPalettes::load(entry);
        }
#endif
        PaletteUtils::describePalette(color == 6 ? "Party" : "Rainbow", color == 6 ? 6 : 11);
        return color == 6 ? CRGBPalette16(PartyColors_p) : CRGBPalette16(RainbowColors_p);
    }

    // After the deck rolled a card's shader and palette: put the chosen ones
    // in their place, and note what is playing for the next arrow press.
    void remoteApplyLook(uint8_t concept, uint8_t motion, RenderMode rMode,
                         ShaderMode &shader, CRGBPalette16 &pal) {
        ShaderMode shaders[SHADER_MODE_COUNT];
        const uint8_t shaderCount = remoteShaders(concept, motion, rMode, shaders);
        const bool newShader = remoteLook.shader >= 0 && remoteLook.shader != int(shader) &&
                               remoteIndexOf(shaders, shaderCount, remoteLook.shader) >= 0;
        if (newShader) shader = ShaderMode(remoteLook.shader);

        int16_t colors[kRemoteMaxColors];
        const uint8_t colorCount = remoteColors(concept, shader, colors);
        const auto &rolled = PaletteUtils::lastPaletteDescription();
        int16_t color = rolled.isSolid ? int16_t(-1) : rolled.id;
        if (remoteIndexOf(colors, colorCount, color) < 0) color = -1;
        if (remoteIndexOf(colors, colorCount, remoteLook.color) >= 0) {
            color = remoteLook.color;
            pal = remoteLoadColor(color);
        } else if (newShader && colorCount) {
            // The kept color does not suit this shader: Rainbow, or the first.
            if (color < 0) color = remoteIndexOf(colors, colorCount, 11) >= 0 ? int16_t(11) : colors[0];
            pal = remoteLoadColor(color);
        } else if (newShader) {
            pal = remoteLoadColor(11); // Uniform Cycle on a shape; Hiphotic ignores it.
        }
        if (shader == MODE_UNIFORM_CYCLE && remoteRainbowCycle(concept)) color = 11;
        remoteShown = {concept, motion, rMode, shader, color};
        remoteStrip = pal;
    }

    // Just before a two-color shape draws: GeometryEngine's own pair roll is
    // its next draw. Settle it here so the page can name the pair.
    void remoteSettlePair(uint8_t concept, const CRGBPalette16 &pal) {
        if (!remotePairCard(concept)) return;
        uint8_t count;
        const auto *pairs = PaletteUtils::shapeColorPairs(count);
        if (pal[0] == CRGB(CRGB::White)) {
            remoteShown.color = kRemotePair + count;
            PaletteUtils::describePalette("Red / Green / Blue / Dark Violet");
            remoteStrip = CRGBPalette16(CRGB(CRGB::Red), CRGB(CRGB::Green), CRGB(CRGB::Blue), CRGB(CRGB::DarkViolet));
            return;
        }
        const int want = remoteLook.color - kRemotePair;
        if (want >= 0 && want < count) remoteForceRoll(count, uint8_t(want));
        const uint8_t pair = remotePeekRoll(count);
        remoteShown.color = kRemotePair + pair;
        PaletteUtils::describePalette(pairs[pair].name);
        for (uint8_t i = 0; i < 16; ++i) remoteStrip[i] = i < 8 ? pairs[pair].c1 : pairs[pair].c2;
    }

    void remotePublishLook() {
        ShaderMode shaders[SHADER_MODE_COUNT];
        int16_t colors[kRemoteMaxColors];
        const uint8_t shaderCount = remoteShaders(remoteShown.concept, remoteShown.motion, remoteShown.rMode, shaders);
        const uint8_t colorCount = remoteColors(remoteShown.concept, remoteShown.shader, colors);
        WebRemote::publishLook(remoteIndexOf(shaders, shaderCount, remoteShown.shader), shaderCount,
                               remoteIndexOf(colors, colorCount, remoteShown.color), colorCount);
        if (!colorCount) return;
        char hex[WebRemote::kMaxStrip + 1];
        for (uint8_t i = 0; i < 16; ++i)
            snprintf(hex + i * 6, 7, "%02X%02X%02X", remoteStrip[i].r, remoteStrip[i].g, remoteStrip[i].b);
        WebRemote::publishStrip(hex);
    }

    bool remoteCardEnabled(int index) {
        const ConceptType card = orderedConcepts[index];
        return card < NUM_SHAPES ? SHAPE_RULES[card].enabled : SCENE_RULES[card - NUM_SHAPES].enabled;
    }

    // The next enabled card in either direction, wrapping.
    int remoteNeighbor(int index, int direction) {
        for (int checked = 0; checked < TOTAL_CONCEPTS; ++checked) {
            index = (index + direction + TOTAL_CONCEPTS) % TOTAL_CONCEPTS;
            if (remoteCardEnabled(index)) break;
        }
        return index;
    }

#include "CardText.h"

    // Place in the viewing order (1 = first shown) to deck index; -1 if none.
    int remoteIndexOfStep(int step) {
        const bool down = TestDemo::animationOrder() == TestDemo::PlaybackOrder::Descending;
        for (int i = 0; i < TOTAL_CONCEPTS; ++i) {
            const int index = down ? TOTAL_CONCEPTS - 1 - i : i;
            if (remoteCardEnabled(index) && --step == 0) return index;
        }
        return -1;
    }

    // Random play (ShowMode.h deals; the list holds deck indexes).
    int remoteShuffledIndex() {
        static uint8_t cards[ShuffleDeal::MAX];
        static ShuffleDeal deal;
        static uint8_t dealt = 0;
        uint8_t count = 0, art = 0;
        for (const bool words : {false, true}) {
            for (int i = 0; i < TOTAL_CONCEPTS; ++i) {
                if (!remoteCardEnabled(i) || billboardCard(orderedConcepts[i]) != words) continue;
                // demoBoost: how often a round plays it (owner, 2026-12-31).
                // Box has a place for each texture: they show the whole volume
                // filled, and each visit brings the next.
                const uint8_t concept = orderedConcepts[i];
                const uint8_t places = concept < NUM_SHAPES ? SHAPE_RULES[concept].demoBoost :
                                                              SCENE_RULES[concept - NUM_SHAPES].demoBoost;
                for (uint8_t n = 0; n < places && count < ShuffleDeal::MAX; ++n) cards[count++] = uint8_t(i);
            }
            if (!words) art = count;
        }
        uint8_t current = 255;
        for (uint8_t i = 0; i < count; ++i)
            if (cards[i] == seqIndex && (current == 255 || i == dealt)) current = i;
        dealt = deal.next(count, art, current, esp_random,
                          [](uint8_t a, uint8_t b) { return cards[a] == cards[b]; });
        return cards[dealt];
    }

    // In order, a card starts with its first Box texture or motion; at random,
    // each visit brings its next one.
    void remoteEnter(int index) {
        seqIndex = index;
        if (!TestDemo::showSettings().inOrder) return;
        const uint8_t concept = orderedConcepts[index];
        if (concept == CONCEPT_SHAPE_BOX) orderedBoxStep = 0;
        states[concept].motionMask = 0;
    }

    // A card chosen outright: it follows the current one in the history.
    void remoteJump(int index) {
        if (remoteCount) remoteCount = remoteCursor + 1;
        remoteEnter(index);
        remoteStart = RemoteStart::NewCard;
    }

    // Called as an ordered card starts, before it consumes any state.
    void remoteRecordStart(uint8_t concept) {
        const RemoteStart start = remoteStart;
        remoteStart = RemoteStart::NewCard;
        if (start == RemoteStart::Replay && remoteCount) {
            const RemoteCardState &card = remoteHistory[remoteCursor];
            orderedBoxStep = card.boxStep;
            states[concept].motionMask = card.motionMask;
            random16_set_seed(card.seed);
            memcpy(remotePicks, card.picks, sizeof(remotePicks));
            remoteLook = card.look;
            return;
        }
        // A tapped version set remotePicks and the deck state already.
        if (start != RemoteStart::Picked) {
            memset(remotePicks, -1, sizeof(remotePicks));
            remoteLook = kRemoteNoLook;
        }
        random16_add_entropy(uint16_t(esp_random()));
        if (start == RemoteStart::NewCard && remoteCount) {
            // A new card follows the current one; anything ahead is dropped.
            if (remoteCursor + 1 == kRemoteHistory) {
                memmove(remoteHistory, remoteHistory + 1, sizeof(remoteHistory[0]) * (kRemoteHistory - 1));
            } else {
                ++remoteCursor;
            }
        }
        remoteCount = remoteCursor + 1 > remoteCount || start == RemoteStart::NewCard ?
            remoteCursor + 1 : remoteCount;
        remoteHistory[remoteCursor] = {int16_t(seqIndex), orderedBoxStep,
                                       states[concept].motionMask, random16_get_seed(), {}, remoteLook};
        memcpy(remoteHistory[remoteCursor].picks, remotePicks, sizeof(remotePicks));
    }

    // Next, by button or because the card's time ran out.
    void remoteNextCard(int direction) {
        if (remoteCursor + 1 < remoteCount) {
            seqIndex = remoteHistory[++remoteCursor].seqIndex;
            remoteStart = RemoteStart::Replay;
        } else {
            remoteEnter(remoteNeighbor(seqIndex, direction));
        }
    }

    bool remoteMoreVersions() {
        const uint8_t concept = orderedConcepts[seqIndex];
        return concept == CONCEPT_SHAPE_BOX ? orderedBoxStep != 0 :
               concept < NUM_SHAPES && states[concept].motionMask != 0;
    }
#endif

    uint16_t textPasses() {
#if CUBINA_WEB_REMOTE
        return TestDemo::showSettings().laps;
#else
        return TEXT_CYCLES;
#endif
    }

    uint16_t pickNormalDeckIndex(uint16_t limit) {
        // Keep FastLED's existing random generator for the normal decks.
        // A full 256-entry deck needs the unbounded byte form at that bound.
        return limit == 256 ? random8() : random8(uint8_t(limit));
    }

    bool isSelfManagedScene(uint8_t concept) {
        // These scenes receive materials from the deck. Do not let the broad
        // legacy "IDs after text" rule bypass their centralized palette routing.
        if (concept == CONCEPT_SCENE_BRUSH_XOR || concept == CONCEPT_SCENE_BRUSH_VORONOI ||
            concept == CONCEPT_SCENE_SINE_WAVE || lissajousCard(concept))
            return false;
        // Lava Lamp uses the deck's palette selection.
        if (concept == CONCEPT_SCENE_LAVA_LAMP) return false;
        return (concept >= CONCEPT_SCENE_HINGE_DANCE && concept <= CONCEPT_SCENE_BOUNCE) ||
               (concept >= CONCEPT_SCENE_RANDOM_FALL && concept <= CONCEPT_SCENE_HELIX) ||
               concept == CONCEPT_SCENE_FLYING_BOX || concept == CONCEPT_SCENE_MOVING_BOXES ||
               (concept >= CONCEPT_SCENE_DNA_SPIRAL && concept <= CONCEPT_SCENE_VECTOR_ARMS) ||
               (concept >= CONCEPT_SCENE_TEXT_FYB && concept < TOTAL_CONCEPTS);
    }

    // --- The Dispatcher ---
    void renderScene(uint8_t concept, ShapeType shape, uint8_t motionIdx, RenderMode rMode, ShaderMode sModeTracker, CRGBPalette16 pal, bool stretch, uint32_t durationMs, bool isTestMode, int currentStep, int totalSteps) {
        MotionType motion = (MotionType)motionIdx;
        const float spinSpeed = shape == SHAPE_OCTAHEDRON ? RATE_OCTAHEDRON_SPIN : RATE_SPIN;
        const uint32_t expandMs = shape == SHAPE_TETRAHEDRON ? MOVE_MS_TETRAHEDRON_EXPAND : MOVE_MS_EXPAND;

        if (concept < NUM_SHAPES) {
            if (motion == MOTION_TUMBLING && (shape == SHAPE_OVOID || shape == SHAPE_CYLINDER || shape == SHAPE_TETRAHEDRON)) rMode = RENDER_SOLID;
            if (motion == MOTION_TUMBLING && shape == SHAPE_BOX) { rMode = RENDER_SOLID; stretch = false; }
        }

        bool rockingSineWave = concept == CONCEPT_SCENE_SINE_WAVE && random8(3) == 0;
        bool wavingCellFullShift = concept == CONCEPT_SCENE_WAVING_CELL_DEEP && random8(2) == 0;
        const bool tartanOrPassingPlanes = concept == CONCEPT_SCENE_TARTAN_OR_PASSING_PLANES;
        bool useTartan = tartanOrPassingPlanes && random8(2) == 0;
#if CUBINA_WEB_REMOTE
        if (concept == CONCEPT_SCENE_SINE_WAVE) rockingSineWave = remoteRoll(0, 2, rockingSineWave) == 1;
        if (concept == CONCEPT_SCENE_WAVING_CELL_DEEP) wavingCellFullShift = remoteRoll(1, 2, wavingCellFullShift) == 1;
        if (tartanOrPassingPlanes) useTartan = remoteRoll(0, 2, useTartan ? 0 : 1) == 0;
#endif
        const char* sceneName = sceneNames[concept];
#if CUBINA_WEB_REMOTE
        remoteSettlePair(concept, pal);
#endif
        if (tartanOrPassingPlanes) sceneName = useTartan ? "Tartan" : "Passing Planes";
        const bool isSelfManaged = isSelfManagedScene(concept);
        const char* displayShader = isSelfManaged ? "Internal" : PaletteUtils::shaderName(sModeTracker);
        const char *displayColor = isSelfManaged
                                       ? "Per-object choices follow"
                                       : (sModeTracker == MODE_HIPHOTIC ? "N/A" : PaletteUtils::getPaletteNameBuffer());
#if INCLUDE_CURATED_PALETTES
        const auto *paletteAudition = concept == CONCEPT_SCENE_PALETTE_AUDITION
            ? &CuratedPalettes::entries[paletteAuditionIndex] : nullptr;
        if (paletteAudition) {
            displayShader = "Linear Flow";
            displayColor = paletteAudition->name;
        }
#endif
        switch (concept) {
            case CONCEPT_SCENE_THE_MATRIX: displayColor = "Green trails / pale tips"; break;
            case CONCEPT_SCENE_NOISE_CLOUDS: displayColor = "Rainbow / noise brightness"; break;
            case CONCEPT_SCENE_METEOR: displayColor = "Rainbow / pale head"; break;
            case CONCEPT_SCENE_PS_IMPACT: displayColor = "Random HSV per meteor / matching splash"; break;
            case CONCEPT_SCENE_PS_FIRE: displayColor = "Fire gradient / heat mapped"; break;
            case CONCEPT_SCENE_EYE_OF_SAURON: displayColor = "Radial Fire / black pupil / blue removed"; break;
            case CONCEPT_SCENE_FRACTAL_CAVERN:
                displayShader = "Fractal contours";
                displayColor = "Rainbow / 8s continuous cycle";
                break;
            case CONCEPT_SCENE_FRACTAL_SCULPTURE:
                displayShader = "Fractal contours";
                displayColor = "Rainbow / 24s continuous cycle";
                break;
            case CONCEPT_SCENE_RECURSIVE_CUBE:
                displayShader = "Synchronized edge trails";
                displayColor = "8 mirrored mice / cycling Rainbow";
                break;
            case CONCEPT_SCENE_FIBONACCI:
                displayShader = "Sweeping golden plane";
                displayColor = "Rainbow / 18s continuous cycle";
                break;
            case CONCEPT_SCENE_COPRIME_WEAVE:
            case CONCEPT_SCENE_PRIME_SYMMETRY:
                displayShader = "Synchronized geometry";
                displayColor = "Rainbow / 18s continuous cycle";
                break;
            case CONCEPT_SCENE_BRUSH_XOR:case CONCEPT_SCENE_BRUSH_VORONOI:
                displayShader = TextureStudies::name(TextureStudies::Brush(concept - CONCEPT_SCENE_BRUSH_XOR));
                break;
            case CONCEPT_SCENE_KALEIDOSCOPE:
                displayShader = "Expanding nested contours";
                displayColor = "Rainbow / filled intersections";
                break;
            case CONCEPT_SCENE_SPRING_SCULPTURE:
                displayShader = "Fast face-to-face spring";
                displayColor = "Rainbow fixed along coil";
                break;
            case CONCEPT_SCENE_VAPOR_BURST:
                displayShader = "Independent ballistic sparks";
                displayColor = "Carried rainbow / burst and reform";
                break;
            case CONCEPT_SCENE_SHAPE_MORPH:
                displayShader = "Continuous geometric morph";
                displayColor = "Per-form static gradient or solid (choices follow)";
                break;
            case CONCEPT_SCENE_FLOATING_RINGS:
                displayShader = "Three torus surfaces";
                displayColor = "Rainbow / gentle hue drift";
                break;
            case CONCEPT_SCENE_PINWHEEL_ARMS: displayColor = "Rainbow / paired arms cycling"; break;
            case CONCEPT_SCENE_PS_BOX: displayColor = "C9 New (ID 53) per ball / 250ms fade"; break;
            case CONCEPT_SCENE_PS_WATERFALL: displayColor = "Ocean (ID 9) / four face copies"; break;
            case CONCEPT_SCENE_PS_GHOST_RIDER: displayColor = "Rainbow (ID 11) / age and hue cycle / white head"; break;
            case CONCEPT_SCENE_WAVING_CELL_DEEP:
                displayShader = "Waving Cell";
                displayColor = "Two colors (choice follows)";
                break;
            case CONCEPT_SCENE_PS_GALAXY: displayColor = "Rainbow (ID 11) / spiral color sweep, full value"; break;
            case CONCEPT_SCENE_PS_ATTRACTOR: displayColor = "Rainbow (ID 11) / spatial and age wave"; break;
            case CONCEPT_SCENE_PS_VOLCANO: displayColor = "Red / Orange Red / Orange / Yellow by age"; break;
            case CONCEPT_SCENE_ATOMIC_ORBITS: displayColor = "Rainbow (ID 11) rings / cycling HSV nucleus"; break;
            case CONCEPT_SCENE_JULIA: displayColor = "Canonical ROYGBIV / 4s hold + 2s transition"; break;
            case CONCEPT_SCENE_AURORA: displayColor = "Green / Pink / Teal / Violet by altitude"; break;
            case CONCEPT_SCENE_COMETS: displayColor = "Rainbow (ID 11) / fading trails"; break;
            case CONCEPT_SCENE_PLANE_TRAILS: displayColor = "Rainbow (ID 11) / fading lanes"; break;
            case CONCEPT_SCENE_DRIFT_ROSE: displayColor = "Rainbow (ID 11) / full value"; break;
            case CONCEPT_SCENE_BLACKHOLE: displayColor = "Rainbow Linear Flow, full value / white center"; break;
            case CONCEPT_SCENE_DNA_SPIRAL: displayColor = "Rainbow (ID 11) / full value"; break;
            case CONCEPT_SCENE_VECTOR_ARMS: displayColor = "Rainbow (ID 11)"; break;
            case CONCEPT_SCENE_PLASMA_ARMS: displayColor = "Rainbow (ID 11)"; break;
            case CONCEPT_SCENE_COLOR_TWINKLES: displayColor = "Rainbow (ID 11) / random swatches"; break;
            case CONCEPT_SCENE_RANDOM_FALL: displayColor = "Blue to Red by height"; break;
            case CONCEPT_SCENE_PIPES: displayColor = "Cycling HSV / common hue"; break;
            case CONCEPT_SCENE_ATOM_SMASHER:
                displayColor = "Two random HSV atoms / Party sparks / white-hot highlights";
                break;
            case CONCEPT_SCENE_FIREWORKS: displayColor = "Burst color choices follow"; break;
            default: break;
        }
        switch (concept) {
            case CONCEPT_SCENE_HULA:
            case CONCEPT_SCENE_TORNADO:
            case CONCEPT_SCENE_CHUNCHUN_SERP:
            case CONCEPT_SCENE_CHUNCHUN_LISSAJOUS:
            case CONCEPT_SCENE_LAVA_LAMP:
            case CONCEPT_SCENE_BPM_CHECKERBOARD:
                displayShader = "Internal palette animation";
                break;
            default: break;
        }
        if (concept == CONCEPT_SCENE_EYE_OF_SAURON) displayShader = "Radial Fire";
        if (tartanOrPassingPlanes) {
            displayColor = useTartan ? "Rainbow (ID 11)" : "Curated mix recipe follows";
        }
        char speedBuf[32] = "N/A";

        if (concept < NUM_SHAPES) {
            if (motion == MOTION_STATIC) sprintf(speedBuf, "Self-Timed");
            else if (motion == MOTION_EXPAND_COLLAPSE) sprintf(speedBuf, "%u ms", expandMs);
            else if (motion == MOTION_SPRING) sprintf(speedBuf, "%u ms", MOVE_MS_SPRING);
            else if (motion == MOTION_TUMBLING) sprintf(speedBuf, "%.2f RPS", RATE_TUMBLE);
            else if (motion == MOTION_SPINNING) sprintf(speedBuf, "%.2f RPS", spinSpeed);

            const char* displayStretch = (shape == SHAPE_BOX || shape == SHAPE_TETRAHEDRON || shape == SHAPE_OCTAHEDRON) ? (stretch ? "Yes" : "No") : "N/A";
            Serial.printf("[%02d/%02d] Concept: %02d | Shape: %-12s | Render: %-9s | Shader: %-16s | Color: %-22s | Motion: %-10s | Stretch: %-3s | Speed: %s\n", 
                currentStep, totalSteps, concept, sceneNames[concept], renderNames[rMode], displayShader, displayColor, motionNames[motion], displayStretch, speedBuf);
#if CUBINA_WEB_REMOTE
            char detail[72];
            snprintf(detail, sizeof(detail), "Render %s | Motion %s | Stretch %s",
                     renderNames[rMode], motionNames[motion], displayStretch);
            char fullName[64];
            remoteCardName(fullName, sizeof(fullName), concept, motion, rMode, sModeTracker, sceneName);
            WebRemote::publishCard(fullName, currentStep, totalSteps, displayShader,
                                   displayColor, speedBuf, speedConstantName(concept, motion), detail);
            remoteShapeVariants(concept, motion, rMode, sModeTracker, pal);
            if (isTestMode) remotePublishLook();
#endif
        }
#if INCLUDE_CURATED_PALETTES
        else if (paletteAudition) {
            Serial.printf("Palette audition [%02u/%02u] | ID %02u | %s | Full Box / Linear Flow\n",
                          unsigned(paletteAuditionIndex + 1), unsigned(CuratedPalettes::count),
                          unsigned(paletteAudition->id), paletteAudition->name);
        }
#endif
        else {
            if (concept == CONCEPT_SCENE_HINGE_DANCE) sprintf(speedBuf, "%u ms", MOVE_MS_HINGE_DANCE);
            else if (concept == CONCEPT_SCENE_SPLAT) sprintf(speedBuf, "%u ms", MOVE_MS_SPLAT);
            else if (concept == CONCEPT_SCENE_BOUNCE) sprintf(speedBuf, "%u ms", MOVE_MS_BOUNCE);
            else if (concept == CONCEPT_SCENE_SADDLE) sprintf(speedBuf, "%.2f RPS", RATE_SADDLE);
            else if (concept == CONCEPT_SCENE_SINE_WAVE) sprintf(speedBuf, "%.2f phase", RATE_SINE_WAVE);
            else if (concept == CONCEPT_SCENE_RAIN) sprintf(speedBuf, "%.1f vel", RATE_RAIN);
            else if (concept == CONCEPT_SCENE_CYCLONE) sprintf(speedBuf, "%.2f RPS", RATE_CYCLONE);
            else if (concept == CONCEPT_SCENE_VERT_STREAMER) sprintf(speedBuf, "%u ms", MOVE_MS_VERT_STREAMER);
            else if (concept == CONCEPT_SCENE_TORNADO) sprintf(speedBuf, "%.2f RPS", RATE_TORNADO);
            else if (concept == CONCEPT_SCENE_HULA) sprintf(speedBuf, "%.2f RPS", RATE_HULA);
            else if (concept == CONCEPT_SCENE_RANDOM_FALL) sprintf(speedBuf, "%.1f vel", RATE_RANDOM_FALL);
            else if (concept == CONCEPT_SCENE_FIREWORKS) sprintf(speedBuf, "Self-Timed");
            else if (concept == CONCEPT_SCENE_PIPES) sprintf(speedBuf, "%u ms", MOVE_MS_PIPES);
            else if (concept == CONCEPT_SCENE_WILD_MOUSE) sprintf(speedBuf, "%u ms", MOVE_MS_WILD_MOUSE);
            else if (concept == CONCEPT_SCENE_ATOM_SMASHER) sprintf(speedBuf, "Self-Timed");
            // This speed is stored as an integer. printf's %f requires a
            // double argument; supplying the integer was undefined behavior.
            else if (concept == CONCEPT_SCENE_WOBBLING_DISH)
                snprintf(speedBuf, sizeof(speedBuf), "%.2f RPM", static_cast<double>(RATE_WOBBLING_DISH));
            else if (concept == CONCEPT_SCENE_HELIX) sprintf(speedBuf, "%u ms", MOVE_MS_HELIX);
            else if (concept == CONCEPT_SCENE_FLYING_BOX) sprintf(speedBuf, "%u ms", MOVE_MS_FLYING_BOX);
            else if (concept == CONCEPT_SCENE_MOVING_BOXES) sprintf(speedBuf, "%.1f vel", RATE_MOVING_BOXES);
            else if (concept == CONCEPT_SCENE_ROLLING_BALL) sprintf(speedBuf, "Self-Timed");
            else if (concept == CONCEPT_SCENE_BOUNCING_BALL) sprintf(speedBuf, "Self-Timed");
            else if (concept == CONCEPT_SCENE_LAVA_LAMP)
                snprintf(speedBuf, sizeof(speedBuf), "%.2fx or %.2fx", RATE_LAVA_LAMP, RATE_LAVA_LAMP_SLOW);
            else if (concept == CONCEPT_SCENE_DNA_SPIRAL) sprintf(speedBuf, "%.2fx", RATE_DNA_SPIRAL);
            else if (concept == CONCEPT_SCENE_DRIFT_ROSE) sprintf(speedBuf, "Spd: %u", RATE_DRIFT_ROSE);
            else if (concept == CONCEPT_SCENE_COLOR_TWINKLES) sprintf(speedBuf, "Spd: %u", FRAME_STEP_COLOR_TWINKLES);
            else if (concept == CONCEPT_SCENE_VECTOR_ARMS) sprintf(speedBuf, "Spd: %u", RATE_VECTOR_ARMS);
            else if (concept == CONCEPT_SCENE_CHUNCHUN_SERP) sprintf(speedBuf, "Spd: %u", RATE_CHUNCHUN);
            else if (lissajousCard(concept)) sprintf(speedBuf, "Spd: %u", RATE_CHUNCHUN);
            else if (concept == CONCEPT_SCENE_BPM_CHECKERBOARD) sprintf(speedBuf, "Spd: %u", RATE_BPM_CHECKERBOARD);
            else if (concept == CONCEPT_SCENE_BOUNCING_BALLS) sprintf(speedBuf, "Self-Timed");
            else if (concept == CONCEPT_SCENE_PINWHEEL_ARMS) sprintf(speedBuf, "Spd: %u",RATE_PINWHEEL_ARMS);
            else if (concept == CONCEPT_SCENE_BLACKHOLE) sprintf(speedBuf, "Self-Timed");
            else if (concept >= CONCEPT_SCENE_TEXT_FYB && concept <= CONCEPT_SCENE_TEXT_ISRAEL)
                sprintf(speedBuf, "%u ms", FRAME_WAIT_MS_TEXT_ICONS);
            else if (concept == CONCEPT_SCENE_RUBIKS) sprintf(speedBuf, "Self-Timed");
            else if (concept == CONCEPT_SCENE_TETRIS) snprintf(speedBuf, sizeof(speedBuf), "%lu sec", static_cast<unsigned long>(max((uint32_t)30, durationMs / 1000)));
            
            Serial.printf("[%02d/%02d] Concept: %02d | Scene: %-17s | Shader: %-16s | Color: %-22s | Speed: %s\n", 
                currentStep, totalSteps, concept, sceneName, displayShader, displayColor, speedBuf);
#if CUBINA_WEB_REMOTE
            char fullName[64];
            remoteCardName(fullName, sizeof(fullName), concept, motion, rMode, sModeTracker, sceneName);
            const char *pageShader = displayShader, *pageColor = displayColor, *pageDetail = "";
            remoteDescribe(concept, pageShader, pageColor, pageDetail);
            WebRemote::publishCard(fullName, currentStep, totalSteps, pageShader, pageColor,
                                   speedBuf, speedConstantName(concept, motion), pageDetail);
            if (isTestMode && !remoteOwnPlanCard(concept)) remotePublishLook();
            // Axis rolls are each effect's next draw (Planes.h, or the call below).
            constexpr const char *axes = "X 33%|Y 33%|Z (vertical) 33%";
            if (concept == CONCEPT_SCENE_PLANE_TRAILS)
                WebRemote::publishVariant(0, "Travels along", axes, remoteEffectRoll(0, 3));
            else if (concept == CONCEPT_SCENE_SADDLE)
                WebRemote::publishVariant(0, "Spins around", axes, remoteEffectRoll(0, 3));
            if (tartanOrPassingPlanes)
                WebRemote::publishVariant(0, "Version", "Tartan 50%|Passing Planes 50%", useTartan ? 0 : 1);
            else if (concept == CONCEPT_SCENE_SINE_WAVE) {
                WebRemote::publishVariant(0, "Version", "Radial wave 67%|Rocking wave 33%", rockingSineWave ? 1 : 0);
                if (rockingSineWave)
                    WebRemote::publishVariant(1, "Rocks around", "X 50%|Y 50%", remoteEffectRoll(1, 2));
                else WebRemote::publishVariant(1, "Waves rise along", axes, remoteEffectRoll(1, 3));
            }
            else if (concept == CONCEPT_SCENE_FIREWORKS)
                WebRemote::publishVariant(0, "Mixed together", "Classic 33%|Loose 33%|Layered 33%", -1, false);
            else if (concept == CONCEPT_SCENE_WAVING_CELL_DEEP) {
                WebRemote::publishVariant(
                    0, "Colors",
                    "Red / green|Red / blue|Gold / blue|Yellow / fuchsia|Green / purple|Cyan / pink|Purple / orange",
                    remoteEffectRoll(0, Boxes::wavingCellPairs));
                WebRemote::publishVariant(1, "Front to back", "Calm 50%|Full shift 50%", wavingCellFullShift ? 1 : 0);
            }
            else if (concept == CONCEPT_SCENE_KALEIDOSCOPE)
                WebRemote::publishVariant(0, "Version", "Hexagon and star 50%|Hexagon and diamond 50%",
                                          remoteEffectRoll(0, 2));
            else if (concept == CONCEPT_SCENE_HINGE_DANCE)
                (void)remoteEffectRoll(0, 2); // Planes.h publishes it
            else if (concept == CONCEPT_SCENE_LAVA_LAMP)
                WebRemote::publishVariant(0, "Version", "Classic 50%|Slow 50%", remoteEffectRoll(0, 2));
#endif
        }

#if CUBINA_CHECK_SPACERS
        SpacerCheck::SceneInfo checkScene;
        checkScene.name = sceneName;
        checkScene.render = concept < NUM_SHAPES ? renderNames[rMode] : "N/A";
        checkScene.motion = concept < NUM_SHAPES ? motionNames[motion] : "Internal";
        checkScene.shader = displayShader;
        checkScene.palette = displayColor;
        checkScene.step = currentStep;
        checkScene.totalSteps = totalSteps;
        checkScene.ordered = isTestMode;

        // Self-managed marquees hide their fixed palette/texture in the old
        // header log. Record the actual background and foreground here so a
        // Pizza/Yes/Cubina failure has useful labels in its one final summary.
        switch (concept) {
            case CONCEPT_SCENE_TEXT_PIZZA:
            case CONCEPT_SCENE_TEXT_CUBINA:
                checkScene.shader = "Noise Field";
                checkScene.palette = "FG Gold / BG Ocean";
                break;
            case CONCEPT_SCENE_TEXT_FYB:
            case CONCEPT_SCENE_TEXT_YEAH:
                checkScene.shader = "Noise Field";
                checkScene.palette = "FG Yellow / BG Lava";
                break;
            case CONCEPT_SCENE_TEXT_YES:
                checkScene.shader = "Noise Field";
                checkScene.palette = "FG White / BG Forest";
                break;
            case CONCEPT_SCENE_TEXT_ISRAEL:
                checkScene.shader = "Linear Flow";
                checkScene.palette = "FG White / BG Ocean";
                break;
            default:
                break;
        }

        SpacerCheck::beginScene(checkScene);
#endif

        if (concept < NUM_SHAPES) { 
            switch(motion) {
                case MOTION_STATIC: Shapes::animateStatic(shape, durationMs, rMode, pal, sModeTracker, stretch); break;
                case MOTION_EXPAND_COLLAPSE:
                    Shapes::animateExpandingCollapsing(shape, durationMs, rMode, pal, sModeTracker, expandMs, stretch);
                    break;
                case MOTION_SPRING:
                    Shapes::animateSpring(shape, durationMs, rMode, pal, sModeTracker, MOVE_MS_SPRING, stretch);
                    break;
                case MOTION_TUMBLING:
                    Shapes::animateTumbling(shape, durationMs, rMode, pal, sModeTracker, RATE_TUMBLE, stretch);
                    break;
                case MOTION_SPINNING:
                    Shapes::animateSpinning(shape, durationMs, spinSpeed, rMode, pal, sModeTracker, stretch);
                    break;
            }
        } 
        else if (concept >= CONCEPT_SCENE_HINGE_DANCE && concept <= CONCEPT_SCENE_BOUNCE) { 
            if (concept == CONCEPT_SCENE_HINGE_DANCE) Planes::animateHingeDance(durationMs, MOVE_MS_HINGE_DANCE);
            else if (concept == CONCEPT_SCENE_SPLAT)  Planes::animateSplat(durationMs, MOVE_MS_SPLAT);
            else Planes::animateBounce(durationMs, MOVE_MS_BOUNCE);
        }
        else if (concept == CONCEPT_SCENE_SADDLE || concept == CONCEPT_SCENE_SINE_WAVE) { 
            if (concept == CONCEPT_SCENE_SADDLE) {
                // Inconsistent on purpose ("a little interesting
                // when inconsistent"): each visit turns around a random axis, and
                // each axis is a different show. Z (vertical): a turntable, the same
                // from all sides. Y: a pinwheel, face-on from the operative side and
                // its opposite, mostly edge-on from the other two. X: tips over and
                // at times lies flat, edge-on to everyone.
                const uint8_t axis = random8(3);
                const float speed = SADDLE_AXIS_SPEED[axis];
                Serial.printf("Saddle | turns around %c | %.2f RPS\n", "XYZ"[axis], speed * RATE_SADDLE);
                Surfaces::animateHyperbolicParaboloid(durationMs, 360.0f * speed * RATE_SADDLE, (Orientation)axis, pal,
                                                      sModeTracker, speed * RATE_SADDLE_FLEX);
            }
            else if (rockingSineWave) {
                // Around X or Y, a coin toss (was always X).
                Surfaces::animateRockingSineWave(durationMs, RATE_SINE_WAVE, pal, sModeTracker, random8(2) == 1);
            } else {
                #ifndef TARGET_2026_CUBOID
                Surfaces::animateSineWave(durationMs, (Orientation)random8(3), WAVE_RADIAL, 360, pal, sModeTracker, RATE_SINE_WAVE);
                #else
                Surfaces::animateSineWaveSplit2026(durationMs, 360, (SplitWaveMode2026)random8(4), pal, sModeTracker, RATE_SINE_WAVE);
                #endif
            }
        }
        else { 
            switch(concept) {
                case CONCEPT_SCENE_TARTAN_OR_PASSING_PLANES:
                    if (useTartan) Patterns::animateTartan(durationMs);
                    else Planes::animatePassingPlanes(durationMs);
                    break;
                case CONCEPT_SCENE_SMASHING_PLANES: Planes::animateSmashingPlanes(durationMs); break;
                case CONCEPT_SCENE_PLASMA_ARMS: Streamers::animatePlasmaArms(durationMs); break;
                case CONCEPT_SCENE_AURORA: Surfaces::animateAurora(durationMs); break;
                case CONCEPT_SCENE_BRUSH_XOR:
                    Boxes::animateBrush(durationMs, TextureStudies::Brush::XorLattice, pal);
                    break;
                case CONCEPT_SCENE_KALEIDOSCOPE:
                    Kaleidoscope::animate(durationMs, random8(2) == 0 ? Kaleidoscope::Look::HexagonStar
                                                                      : Kaleidoscope::Look::HexagonDiamond);
                    break;
                case CONCEPT_SCENE_BRUSH_VORONOI:
                    Boxes::animateBrush(durationMs, TextureStudies::Brush::Voronoi, pal);
                    break;
                case CONCEPT_SCENE_WAVING_CELL_DEEP:
                    Boxes::animateWavingCellDeep(durationMs, random8(Boxes::wavingCellPairs), wavingCellFullShift);
                    break;
                case CONCEPT_SCENE_FRACTAL_CAVERN: Surfaces::animateFractalCavern(durationMs); break;
                case CONCEPT_SCENE_FRACTAL_SCULPTURE: Surfaces::animateFractalSculpture(durationMs); break;
                case CONCEPT_SCENE_RECURSIVE_CUBE: Surfaces::animateRecursiveCube(durationMs); break;
                case CONCEPT_SCENE_FIBONACCI: Surfaces::animateFibonacci(durationMs); break;
                case CONCEPT_SCENE_COPRIME_WEAVE: Surfaces::animateCoprimeWeave(durationMs); break;
                case CONCEPT_SCENE_PRIME_SYMMETRY: Surfaces::animatePrimeSymmetry(durationMs); break;
                case CONCEPT_SCENE_PALETTE_REVIEW: PaletteReview::animate(); break;
#if INCLUDE_CURATED_PALETTES
                case CONCEPT_SCENE_PALETTE_AUDITION:
                    Shapes::animateStatic(SHAPE_BOX, durationMs, RENDER_SOLID,
                                          CuratedPalettes::load(*paletteAudition), MODE_LINEAR_FLOW);
                    break;
#endif
                case CONCEPT_SCENE_COMETS: Streamers::animateComets(durationMs); break;
                case CONCEPT_SCENE_PLANE_TRAILS: Planes::animatePlaneTrails(durationMs); break;
                case CONCEPT_SCENE_THE_MATRIX: Patterns::animateTheMatrix(durationMs); break;
                case CONCEPT_SCENE_NOISE_CLOUDS: Streamers::animateNoiseClouds(durationMs); break;
                case CONCEPT_SCENE_METEOR: Streamers::animateMeteor(durationMs); break;
                case CONCEPT_SCENE_PS_IMPACT: Explosions::animatePSImpact(durationMs); break;
                case CONCEPT_SCENE_PS_FIRE: Flows::animateFire(durationMs); break;
                case CONCEPT_SCENE_EYE_OF_SAURON:
                    EyeOfSauron::animateEyeOfSauron(durationMs);
                    break;
                case CONCEPT_SCENE_PS_VOLCANO: {
                    Flows::PSVolcanoSettings settings;
                    settings.plumeWidthScale = 1.5f;
                    Flows::animatePSVolcano(durationMs, settings);
                    break;
                }
                case CONCEPT_SCENE_PS_BOX: Balls::animatePSBox(durationMs); break;
                case CONCEPT_SCENE_PS_WATERFALL: Flows::animatePSWaterfall(durationMs); break;
                case CONCEPT_SCENE_PS_GHOST_RIDER: Streamers::animateGhostRider(durationMs); break;
                case CONCEPT_SCENE_PS_GALAXY: {
                    Swirls::GalaxySettings settings;
                    settings.arms = random8(2, 4);
                    settings.rate = RATE_GALAXY;
#if CUBINA_WEB_REMOTE
                    settings.arms = 2 + remoteRoll(0, 2, settings.arms - 2);
                    WebRemote::publishVariant(0, "Version", "Two arms 50%|Three arms 50%", settings.arms - 2);
#endif
                    Swirls::animatePSGalaxy(durationMs, settings);
                    break;
                }
                case CONCEPT_SCENE_PS_ATTRACTOR: {
                    Swirls::AttractorSettings settings;
                    settings.ageColor = true;
                    Swirls::animateAttractor(durationMs, settings, RainbowColors_p);
                    break;
                }
                case CONCEPT_SCENE_ATOMIC_ORBITS: Swirls::animateAtomicOrbits(durationMs); break;
                case CONCEPT_SCENE_JULIA: Surfaces::animateJulia(durationMs); break;
                case CONCEPT_SCENE_RAIN: {
                    uint8_t drops = random8(1, 4);
#if CUBINA_WEB_REMOTE
                    drops = 1 + remoteRoll(0, 3, drops - 1);
                    WebRemote::publishVariant(0, "Version", "Light rain 33%|Medium rain 33%|Heavy rain 33%", drops - 1);
#endif
                    Patterns::animateRain(durationMs, drops * RATE_RAIN_DROPS, RATE_RAIN, pal, sModeTracker);
                    break;
                }
                case CONCEPT_SCENE_CYCLONE:
                    Swirls::animateCyclone(durationMs, random8(2, 3), 0.04f, pal, sModeTracker, RATE_CYCLONE);
                    break;
                case CONCEPT_SCENE_VERT_STREAMER:
                    Streamers::animateVerticalStreamer(durationMs, MOVE_MS_VERT_STREAMER, 0.1875f, pal, sModeTracker);
                    break;
                case CONCEPT_SCENE_TORNADO: Swirls::animateTornado(durationMs, pal, RATE_TORNADO); break;
                case CONCEPT_SCENE_SPRING_SCULPTURE: SpringSculpture::animate(durationMs); break;
                case CONCEPT_SCENE_VAPOR_BURST: SculptureBurst::animate(durationMs); break;
                case CONCEPT_SCENE_SHAPE_MORPH: ShapeMorph::animate(durationMs); break;
                case CONCEPT_SCENE_FLOATING_RINGS: Streamers::animateFloatingRings(durationMs); break;
                case CONCEPT_SCENE_HULA: Streamers::animateHula(durationMs, pal, RATE_HULA, RATE_HULA_COLOR); break;
                case CONCEPT_SCENE_RANDOM_FALL:
                    Patterns::animateRandomFall(durationMs, RATE_RANDOM_FALL, RATE_RANDOM_FALL * 2.0f,
                                                RATE_RANDOM_FALL_STARTS);
                    break;
                case CONCEPT_SCENE_FIREWORKS: Explosions::animateFireworks(durationMs); break;
                case CONCEPT_SCENE_PIPES: Streamers::animateVerticalPipes(durationMs, MOVE_MS_PIPES); break;
                case CONCEPT_SCENE_WILD_MOUSE:
                    Streamers::animateWildMouse(durationMs, MOVE_MS_WILD_MOUSE);
                    break;
                case CONCEPT_SCENE_ATOM_SMASHER: Explosions::animateAtomSmasher(durationMs); break;
                case CONCEPT_SCENE_WOBBLING_DISH:
                    Surfaces::animateWobblingDish(durationMs, false, RATE_WOBBLING_DISH);
                    break;
                case CONCEPT_SCENE_HELIX: Streamers::animateWhatTheHelix(durationMs, MOVE_MS_HELIX); break;
                case CONCEPT_SCENE_FLYING_BOX: Boxes::animateFlyingBox(durationMs, MOVE_MS_FLYING_BOX); break;
                case CONCEPT_SCENE_MOVING_BOXES: Boxes::animateMovingBoxes(durationMs, RATE_MOVING_BOXES); break;
                case CONCEPT_SCENE_ROLLING_BALL: {
                    RenderMode ballMode = random8(100) < 30 ? RENDER_SHELL : RENDER_SOLID;
#if CUBINA_WEB_REMOTE
                    ballMode = remoteRoll(0, 2, ballMode == RENDER_SHELL) ? RENDER_SHELL : RENDER_SOLID;
                    WebRemote::publishVariant(0, "Version", "Solid ball 70%|Hollow ball 30%",
                                              ballMode == RENDER_SHELL ? 1 : 0);
#endif
                    Balls::animateRollingBall(durationMs, ballMode, pal, sModeTracker);
                    break;
                }
                case CONCEPT_SCENE_BOUNCING_BALL:  Balls::animateBouncingBall(durationMs); break;
                
                case CONCEPT_SCENE_DNA_SPIRAL:     Streamers::animateDNASpiral(durationMs, RainbowColors_p, RATE_DNA_SPIRAL, RATE_DNA_SPIRAL_COLOR); break;
                case CONCEPT_SCENE_DRIFT_ROSE:
                    Streamers::animateDriftRose3D(durationMs, RainbowColors_p, RATE_DRIFT_ROSE, nullptr, nullptr, 0,
                                                  true);
                    break;
                case CONCEPT_SCENE_COLOR_TWINKLES:
                    Patterns::animateColorTwinkles(durationMs, FRAME_STEP_COLOR_TWINKLES, 128);
                    break;
                case CONCEPT_SCENE_VECTOR_ARMS: Streamers::animateVectorArms(durationMs, RATE_VECTOR_ARMS); break;
                case CONCEPT_SCENE_CHUNCHUN_SERP:
                    Streamers::animateChunchunVolumetric(durationMs, pal, RATE_CHUNCHUN, 32);
                    break;
                case CONCEPT_SCENE_CHUNCHUN_LISSAJOUS:
                    Streamers::animateChunchunLissajous(durationMs, pal, RATE_CHUNCHUN);
                    break;
                case CONCEPT_SCENE_BPM_CHECKERBOARD:
                    Patterns::animateBpmVolumetric(durationMs, pal, RATE_BPM_CHECKERBOARD, BPM_CHECKERBOARD);
                    break;
                case CONCEPT_SCENE_BOUNCING_BALLS: Balls::animateBouncingBalls(durationMs, pal); break;
                case CONCEPT_SCENE_PINWHEEL_ARMS:
                    Swirls::animatePinwheelArms(max(durationMs, Swirls::pinwheelArmsCycleMs), RATE_PINWHEEL_ARMS, true);
                    break;
                case CONCEPT_SCENE_BLACKHOLE: Swirls::animateBlackHole(durationMs); break;

                case CONCEPT_SCENE_LAVA_LAMP: {
                    // Keep it slow: 2.5x was too fast for a lava lamp.
                    if (random8(2) == 0) Balls::animateLavaLamp(durationMs, RATE_LAVA_LAMP, 0.20f, pal);
                    else Balls::animateLavaLamp(durationMs, RATE_LAVA_LAMP_SLOW, 0.20f, pal);
                    break;
                }

                // --- Billboard deck ---
                case CONCEPT_SCENE_TEXT_FYB: 
                    Letters::scrollTextCycles("Fuck Yer `C27` Burn", textPasses(), 1.0f, 1.0f, FRAME_WAIT_MS_TEXT_ICONS, CRGB::Yellow, LavaColors_p, MODE_NOISE_FIELD, true, 75); break;
                case CONCEPT_SCENE_ICONS_CCW: 
                    Icons::scrollIcons("{(1.2.3),(4.5.6),(7.8.9.10),(11.12.13.14),(15.16.17.18),(19.20),21,22,23,24,25,26,27,28,30,31,32}", durationMs, FRAME_WAIT_MS_TEXT_ICONS, 120, false); break;
                case CONCEPT_SCENE_ICONS_CW: 
                    Icons::scrollIcons("{(1.2.3),(4.5.6),(7.8.9.10),(11.12.13.14),(15.16.17.18),(19.20),21,22,23,24,25,26,27,28,30,31,32}", durationMs, FRAME_WAIT_MS_TEXT_ICONS, 120, true); break;
                case CONCEPT_SCENE_TEXT_PIZZA: 
                    Letters::scrollTextCycles("`R30` KINKY PIZZA `R30`", textPasses(), 1.0f, 1.0f, FRAME_WAIT_MS_TEXT_ICONS, CRGB::Gold, OceanColors_p, MODE_NOISE_FIELD, false, 75); break;
                case CONCEPT_SCENE_TEXT_CUBINA: 
                    Letters::scrollTextCycles("`(4.5.6)` CUBINA `C27`", textPasses(), 1.0f, 1.0f, FRAME_WAIT_MS_TEXT_ICONS, CRGB::Gold, OceanColors_p, MODE_NOISE_FIELD, false, 75); break;
                case CONCEPT_SCENE_TEXT_YES: 
                    Letters::scrollTextCycles("`25` Just Say Yes `24`", textPasses(), 1.0f, 1.0f, FRAME_WAIT_MS_TEXT_ICONS, CRGB::White, ForestColors_p, MODE_NOISE_FIELD, false, 85); break;
                case CONCEPT_SCENE_TEXT_YEAH: 
                    Letters::scrollTextCycles("`C27` FUCK `23` YEAH! `28`", textPasses(), 1.0f, 1.0f, FRAME_WAIT_MS_TEXT_ICONS, CRGB::Yellow, LavaColors_p, MODE_NOISE_FIELD, false, 75); break;
                case CONCEPT_SCENE_TEXT_ISRAEL: 
                    Letters::scrollTextCycles("`HeM` `HySral` `HHy` `29`", textPasses(), 1.0f, 1.0f, FRAME_WAIT_MS_TEXT_ICONS, CRGB::White, OceanColors_p, MODE_LINEAR_FLOW, false, 75, true); 
                    break;
                            
                // --- Games ---
                case CONCEPT_SCENE_RUBIKS:
                    Rubiks::runScrambleAndSolveShow(); break;
                case CONCEPT_SCENE_TETRIS: {
                    Tetris game; game.animate(max((uint32_t)30, durationMs / 1000), Tetris::SPEED_FAST); break;
                }
            }
        }

#if CUBINA_CHECK_SPACERS
        // Every show() above has completed before this point. Emit exactly
        // one summary for this invocation, after its routine has returned.
        SpacerCheck::endScene();
#endif
    }
}

// =========================================================================================
// Public namespace implementation
// =========================================================================================

namespace TestDemo {

    PlaybackOrder &animationOrder() {
        // Descending = the viewing order: orderedConcepts is listed in
        // reverse, so this starts with the Box textures, then the other
        // shapes, then the scenes, text last (BurnCube too).
        static PlaybackOrder order = PlaybackOrder::Descending;
#if CUBINA_CHECK_SPACERS
        // The requested baseline is the complete randomized playlist.
        // Keep any local ten-second duration settings elsewhere in this file.
        order = PlaybackOrder::Shuffled;
#endif
        return order;
    }

    void runAnimation() {
        stopPlayback();

        for (;;) {
            runEngine(animationOrder() != PlaybackOrder::Shuffled);
        }
    }

    void Detail::advanceAnimation() {
        if (animationSceneOrdered && seqIndex >= 0 && seqIndex < TOTAL_CONCEPTS) {
            // Shuffled decks already moved their cursor before drawing.
            // Ordered playback also accepts Next between app calls, when
            // stopPlayback has cleared animationSceneActive. CubeSystem
            // consumes the revision at that checkpoint before relaunching.
            if (orderedConcepts[seqIndex] == CONCEPT_SHAPE_BOX && orderedBoxStep != 0) return;
#if INCLUDE_CURATED_PALETTES
            if (orderedConcepts[seqIndex] == CONCEPT_SCENE_PALETTE_AUDITION) {
                if (++paletteAuditionIndex < CuratedPalettes::count) return;
                paletteAuditionIndex = 0;
            }
#endif
            seqIndex += animationOrder() == PlaybackOrder::Descending ? -1 : 1;
        }
    }

    void Detail::stopAnimation() {
        Detail::animationDurationHeld() = false;
        animationSceneActive = false;
#if CUBINA_WEB_REMOTE
        Detail::remoteCard().active = false;
#endif
    }

#if CUBINA_WEB_REMOTE
    void remoteStep(RemoteStep step) {
        if (!animationSceneOrdered) {
            // Shuffled deck: its cursor already moved past the current card.
            int &index = playingArt ? artIndex : billboardIndex;
            if (step == RemoteStep::Remix && index > 0) index -= 1;
            else if (step == RemoteStep::Previous) index = index >= 2 ? index - 2 : 0;
            return;
        }
        if (remoteCount == 0) return;
        const int direction = animationOrder() == PlaybackOrder::Descending ? -1 : 1;
        if (step == RemoteStep::Next) {
            remoteNextCard(direction);
        } else if (step == RemoteStep::Previous) {
            if (remoteCursor > 0) {
                --remoteCursor;
            } else {
                // Before the first card played: the one above it in the deck.
                const int index = remoteNeighbor(seqIndex, -direction);
                if (remoteCount < kRemoteHistory) ++remoteCount;
                memmove(remoteHistory + 1, remoteHistory, sizeof(remoteHistory[0]) * (remoteCount - 1));
                const ConceptType card = orderedConcepts[index];
                remoteHistory[0] = {int16_t(index),
                                    card == CONCEPT_SHAPE_BOX ? uint8_t(0) : orderedBoxStep,
                                    card < TOTAL_CONCEPTS ? states[card].motionMask : uint16_t(0),
                                    uint16_t(esp_random()), {-1, -1, -1}, kRemoteNoLook};
            }
            seqIndex = remoteHistory[remoteCursor].seqIndex;
            remoteStart = RemoteStart::Replay;
        } else {
            // Remix: same card, its next motion/texture, fresh random choices.
            remoteStart = RemoteStart::NewVersion;
        }
    }

    void remoteGoTo(int step) {
        const int index = remoteIndexOfStep(step);
        if (index >= 0) remoteJump(index);
    }

    void remoteGoRandom() { remoteJump(remoteShuffledIndex()); }

    void remoteGoOn() {
        if (!showSettings().inOrder || remoteCount == 0) remoteGoRandom();
        else if (remoteMoreVersions()) remoteStart = RemoteStart::NewVersion;
        else remoteNextCard(animationOrder() == PlaybackOrder::Descending ? -1 : 1);
    }

    bool remoteCardText(int step, const char *&group, const char *&name, const char *&text) {
        const int index = remoteIndexOfStep(step);
        if (index < 0) return false;
        const uint8_t concept = orderedConcepts[index];
        group = "More";
        name = sceneNames[concept];
        text = "";
        for (const CardText &card : kCardText) {
            if (card.concept != concept) continue;
            group = card.group;
            name = card.name;
            text = card.text;
        }
        return true;
    }

    void remotePlan(TexturePlan &plan) {
        remoteApplyLook(remoteShown.concept, remoteShown.motion, remoteShown.rMode, plan.sMode, plan.palette);
        plan.color = PaletteUtils::lastPaletteDescription();
        WebRemote::publishMaterial(PaletteUtils::shaderName(plan.sMode),
                                   plan.sMode == MODE_HIPHOTIC ? "N/A" : PaletteUtils::getPaletteNameBuffer());
        if (animationSceneOrdered) remotePublishLook();
    }

    void remoteLogged(const char *effect, ShaderMode shader, const PaletteDescription &color, unsigned object) {
        if (!animationSceneActive) return; // The audio deck logs here too.
        const uint8_t concept = remoteShown.concept;
        char look[44];
        char paint[28];
        if (shader == MODE_HIPHOTIC) snprintf(paint, sizeof(paint), "its own colors");
        else if (color.isSolid) snprintf(paint, sizeof(paint), "#%02X%02X%02X", color.solidColor.r,
                                         color.solidColor.g, color.solidColor.b);
        else snprintf(paint, sizeof(paint), "%s", color.name);
        snprintf(look, sizeof(look), "%s + %s", PaletteUtils::shaderName(shader), paint);

        if (concept == CONCEPT_SCENE_SHAPE_MORPH) {
            // "initial", then one "next" per change: now -> becoming.
            static char now[44], coming[44];
            char line[96];
            memcpy(now, coming, sizeof(now));
            memcpy(coming, look, sizeof(coming));
            if (strstr(effect, "initial")) snprintf(line, sizeof(line), "%s", look);
            else snprintf(line, sizeof(line), "%s → %s", now, coming);
            WebRemote::publishMaterial("Continuous geometric morph", line);
            return;
        }
        if (remoteOneLookAtATime(concept)) {
            WebRemote::publishMaterial(PaletteUtils::shaderName(shader), paint);
            return;
        }
        const char *label = remotePartsLabel(concept);
        if (!label) return;
        if (concept == CONCEPT_SCENE_BOUNCE) object = effect[strlen(effect) - 1] - 'X' + 1; // "Plane Bounce X"
        static char parts[200];
        if (object <= 1) parts[0] = 0;
        const size_t used = strlen(parts);
        snprintf(parts + used, sizeof(parts) - used, "%s%s", used ? "|" : "",
                 concept == CONCEPT_SCENE_WILD_MOUSE ? paint : look);
        WebRemote::publishVariant(2, label, parts, -1, false);
    }

    void remoteStepLook(bool color, int direction) {
        if (!animationSceneOrdered || remoteCount == 0) return;
        // Same card, same seed: only the shader or color differs.
        RemoteCardState &card = remoteHistory[remoteCursor];
        remoteStart = RemoteStart::Replay;
        const auto next = [direction](int at, int count) {
            return at < 0 ? (direction > 0 ? 0 : count - 1) : (at + direction + count) % count;
        };
        if (color) {
            int16_t colors[kRemoteMaxColors];
            const uint8_t count = remoteColors(remoteShown.concept, remoteShown.shader, colors);
            if (count) card.look.color = colors[next(remoteIndexOf(colors, count, remoteShown.color), count)];
            return;
        }
        ShaderMode shaders[SHADER_MODE_COUNT];
        const uint8_t count = remoteShaders(remoteShown.concept, remoteShown.motion, remoteShown.rMode, shaders);
        if (!count) return;
        // Keep the palette now showing. One chosen earlier stays remembered
        // through shaders that cannot use it.
        if (card.look.color < 0) card.look.color = remoteShown.color;
        const int at = next(remoteIndexOf(shaders, count, remoteShown.shader), count);
        // Box's shader is its texture version, so Remix carries on from it.
        if (remoteShown.concept == CONCEPT_SHAPE_BOX) card.boxStep = uint8_t(at);
        else card.look.shader = int8_t(shaders[at]);
    }

    void remotePickVersion(uint8_t line, uint8_t index) {
        if (!animationSceneOrdered || remoteCount == 0 || line >= WebRemote::kVariantLines) return;
        const uint8_t concept = orderedConcepts[seqIndex];
        const RemoteCardState &card = remoteHistory[remoteCursor];
        orderedBoxStep = card.boxStep;
        states[concept].motionMask = card.motionMask;
        if (concept < NUM_SHAPES && line == 0) {
            // Motions and Box textures are deck state, not die rolls.
            memset(remotePicks, -1, sizeof(remotePicks));
            if (concept == CONCEPT_SHAPE_BOX) {
                if (index < boxShaderCount) orderedBoxStep = index;
                remoteLook = kRemoteNoLook;
            } else {
                uint8_t seen = 0;
                const uint16_t allowed = SHAPE_RULES[concept].allowedMotions;
                for (uint8_t i = 0; i <= MOTION_SPINNING; ++i) {
                    if ((allowed & (1 << i)) && seen++ == index) states[concept].motionMask = allowed & ~((1 << i) - 1);
                }
            }
        } else {
            // Keep the card's other choices as they are now showing.
            for (uint8_t i = 0; i < WebRemote::kVariantLines; ++i) {
                remotePicks[i] = concept < NUM_SHAPES && i == 0 ? int8_t(-1) : int8_t(WebRemote::shownVariant(i));
            }
            remotePicks[line] = int8_t(index);
        }
        remoteStart = RemoteStart::Picked;
    }
#endif

    // One X sheet of the startup test: 16 colors around the hue wheel, then white.
    // at: the X position it is drawn at.
    static void testSheet(uint8_t x, uint8_t at) {
        static const CRGB colors[16] = {
            CRGB::Red, CRGB::OrangeRed, CRGB::Orange, CRGB::Gold,
            CRGB::Yellow, CRGB::Chartreuse, CRGB::Green, CRGB::MediumSpringGreen,
            CRGB::Cyan, CRGB::DeepSkyBlue, CRGB::Blue, CRGB::Indigo,
            CRGB::DarkViolet, CRGB::Magenta, CRGB::DeepPink, CRGB::White
        };
        for (uint8_t y = 0; y < RNDR_Y; y++) {
            for (uint8_t z = 0; z < RNDR_Z; z++) setVoxel(at, y, z, colors[x % 16]);
        }
    }

    void runHardwareWiringTest() {
        Serial.println("\n--- Starting fast boot diagnostic ---");
        Serial.println("Test 1: Rainbow hold (5 s)...");
        clearAll();
        for (uint8_t x = 0; x < RNDR_X; x++) testSheet(x, x);
        showCube();
        delay(5000);

        Serial.println("Test 2: Sweeping X-Planes (Left to Right)...");
        for (uint8_t x = 0; x < RNDR_X; x++) {
            clearAll();
            testSheet(x, x);
            showCube(); delay(600);
        }
        clearAll(); showCube();
        Serial.println("--- Boot diagnostic complete ---\n");
    }

    void runTestPattern(bool sweep) {
        // Shown again and again: showCube() is where another choice ends this.
        const auto hold = [](uint32_t ms) {
            const uint32_t start = millis();
            do showCube(); while (uint32_t(millis() - start) < ms);
        };
        // The BurnCube's pattern is turned 180 degrees about the vertical axis
        // (owner, 2027-01-01). Each sheet is one solid color, so that is X
        // reversed. The startup test keeps the wiring order on both cubes.
        const auto place = [](uint8_t x) -> uint8_t {
#ifdef HARDWARE_BURNCUBE
            return RNDR_X - 1 - x;
#else
            return x;
#endif
        };
        for (;;) {
            clearAll();
            for (uint8_t x = 0; x < RNDR_X; x++) testSheet(x, place(x));
            hold(5000);
            if (!sweep) continue;
            for (uint8_t x = 0; x < RNDR_X; x++) {
                clearAll();
                testSheet(x, place(x));
                hold(600);
            }
        }
    }

    void runEngine(bool isTestMode) {
        const int ART_DECK_REPETITIONS       = 1;  
        const int BILLBOARD_DECK_REPETITIONS = 1;  
        // Normal playback durations. The ordered test branch below retains
        // its separate ten-second duration for deliberate regression runs.
        //const uint32_t DURATION_ART_MS = 30000;
        //const uint32_t DURATION_BILLBOARD_MS = 20000;
        const uint32_t DURATION_ART_MS = 10000;
        const uint32_t DURATION_BILLBOARD_MS = 10000;
        
        
        uint32_t durationMs;


        uint8_t concept = 0;
        int currentStep = 0, totalSteps = 0;

        if (isTestMode) {
            const int direction = animationOrder() == PlaybackOrder::Descending ? -1 : 1;
#if CUBINA_WEB_REMOTE
            if (seqIndex < 0 && !showSettings().inOrder) seqIndex = remoteShuffledIndex();
#endif
            // Signed cursor wraps in either direction and skips disabled cards.
            // Shape motion exhaustion still happens before moving to a card.
            for (int checked = 0; checked < TOTAL_CONCEPTS; ++checked) {
                if (seqIndex < 0 || seqIndex >= TOTAL_CONCEPTS) {
                    seqIndex = direction < 0 ? TOTAL_CONCEPTS - 1 : 0;
                }
                const ConceptType candidate = orderedConcepts[seqIndex];
                const bool enabled = candidate < NUM_SHAPES ?
                    SHAPE_RULES[candidate].enabled : SCENE_RULES[candidate - NUM_SHAPES].enabled;
                if (enabled) {
                    break;
                }
                seqIndex += direction;
            }
            concept = orderedConcepts[seqIndex];
#if CUBINA_WEB_REMOTE
            remoteRecordStart(concept);
#endif
#if CUBINA_WEB_REMOTE
            // The owner's page sets these. Each Box texture and shape motion
            // has the whole time.
            durationMs = billboardCard(concept) ? uint32_t(showSettings().laps) * ShowSettings::ICON_LAP_MS :
                                                  uint32_t(showSettings().seconds) * 1000;
#elif defined(HARDWARE_BURNCUBE)
            // BurnCube: 30 s per animation and 20 s of icons (two laps of the
            // cube), as in July. Messages count passes instead (TEXT_CYCLES).
            // Each Box texture and shape motion is its own step.
            durationMs = billboardCard(concept) ? 20000 : 30000;
#else
            durationMs = 10000;
#endif
            // Serial positions describe playable cards, not disabled table slots.
            // Repeated textures/motions retain the same card number.
            for (int i = 0; i < TOTAL_CONCEPTS; ++i) {
                const ConceptType card = orderedConcepts[i];
                const bool enabled = card < NUM_SHAPES ?
                    SHAPE_RULES[card].enabled : SCENE_RULES[card - NUM_SHAPES].enabled;
                if (!enabled) continue;
                ++totalSteps;
                if (direction < 0 ? i >= seqIndex : i <= seqIndex) ++currentStep;
            }

        } else {
            if (!decksBuilt) {
                for (int i = 0; i < TOTAL_CONCEPTS; i++) {
                    bool enabled = (i < NUM_SHAPES) ? SHAPE_RULES[i].enabled : SCENE_RULES[i - NUM_SHAPES].enabled;
                    if (enabled) {
                        uint8_t weight = (i < NUM_SHAPES) ? SHAPE_RULES[i].demoBoost : SCENE_RULES[i - NUM_SHAPES].demoBoost;
                        bool isBillboard = billboardCard(i);
                        
                        for (int w = 0; w < weight; w++) {
                            if (isBillboard && billboardDeckSize < 256) billboardDeck[billboardDeckSize++] = i;
                            else if (!isBillboard && artDeckSize < 256) artDeck[artDeckSize++] = i;
                        }
                    }
                }
                decksBuilt = true;
            }

            if (playingArt && artDeckSize > 0) {
                if (artIndex >= artDeckSize) {
                    currentArtRep++;
                    if (currentArtRep > ART_DECK_REPETITIONS && billboardDeckSize > 0) {
                        // Switch to Billboard
                        playingArt = false; 
                        currentBillboardRep = 1; // Start cleanly at 1
                        billboardIndex = 0;
                        
                        Detail::shuffleDeck(billboardDeck, billboardDeckSize, pickNormalDeckIndex);
                        Serial.printf("\n=======================================\n   Shuffling the billboard deck (Play %d of %d)! \n=======================================\n", currentBillboardRep, BILLBOARD_DECK_REPETITIONS);
                    } else {
                        // Loop Art
                        artIndex = 0;
                        shuffledBoxStep = 0;
                        Detail::shuffleDeck(artDeck, artDeckSize, pickNormalDeckIndex);
                        Serial.printf("\n=======================================\n   Shuffling the art deck (Play %d of %d)! \n=======================================\n", currentArtRep, ART_DECK_REPETITIONS);
                    }
                }
            } else if (!playingArt && billboardDeckSize > 0) {
                if (billboardIndex >= billboardDeckSize) {
                    currentBillboardRep++;
                    if (currentBillboardRep > BILLBOARD_DECK_REPETITIONS && artDeckSize > 0) {
                        // Switch to Art
                        playingArt = true; 
                        currentArtRep = 1; // Start cleanly at 1
                        artIndex = 0; 
                        shuffledBoxStep = 0;
                        
                        Detail::shuffleDeck(artDeck, artDeckSize, pickNormalDeckIndex);
                        Serial.printf("\n=======================================\n   Shuffling the art deck (Play %d of %d)! \n=======================================\n", currentArtRep, ART_DECK_REPETITIONS);
                    } else {
                        // Loop Billboard
                        billboardIndex = 0;
                        Detail::shuffleDeck(billboardDeck, billboardDeckSize, pickNormalDeckIndex);
                        Serial.printf("\n=======================================\n   Shuffling the billboard deck (Play %d of %d)! \n=======================================\n", currentBillboardRep, BILLBOARD_DECK_REPETITIONS);
                    }
                }
            }

            // --- Fetching the concept ---
            if (playingArt && artDeckSize > 0) {
                 concept = artDeck[artIndex++];
                 durationMs = DURATION_ART_MS; 
                 currentStep = artIndex; 
                 totalSteps = artDeckSize;
            } else if (!playingArt && billboardDeckSize > 0) {
                 concept = billboardDeck[billboardIndex++];
                 durationMs = DURATION_BILLBOARD_MS; 
                 currentStep = billboardIndex; 
                 totalSteps = billboardDeckSize;
            } else {
                concept = 0; durationMs = 15000; currentStep = 1; totalSteps = 1;
            }
        }

        ShapeType shape = SHAPE_SPHERE;
        uint8_t motion = 0;
        RenderMode rMode = RENDER_SOLID;
        ShaderMode sModeTracker = MODE_SOLID;
        CRGBPalette16 pal = PartyColors_p;
        bool stretch = true;

        if (concept < NUM_SHAPES) {
            shape = (ShapeType)concept;
            uint16_t allowedMotions = SHAPE_RULES[concept].allowedMotions;
            uint8_t allowedRenders = SHAPE_RULES[concept].allowedRenders;

            if (isTestMode) motion = popLowestBit(states[concept].motionMask, allowedMotions);
            else {
                uint8_t mPool[5]; uint8_t mn = 0;
                for (int i = 0; i <= MOTION_SPINNING; i++) if (allowedMotions & (1 << i)) mPool[mn++] = i;
                motion = mPool[random8(mn)];
            }

            uint8_t rPool[3]; uint8_t rn = 0;
            for (int i = 0; i < 3; i++) if (allowedRenders & (1 << i)) rPool[rn++] = i;
            rMode = (RenderMode)rPool[random8(rn)];
#if CUBINA_WEB_REMOTE
            if (concept == CONCEPT_SHAPE_TETRAHEDRON && motion == MOTION_EXPAND_COLLAPSE) {
                rMode = remoteRoll(1, 2, rMode == RENDER_WIREFRAME) ? RENDER_WIREFRAME : RENDER_SOLID;
            }
#endif
            
            bool allowSolid = (rMode != RENDER_WIREFRAME) && (random8(100) < 25); 
            if (shape == SHAPE_BOX) stretch = (motion != MOTION_TUMBLING);
            else stretch = (motion != MOTION_SPRING) && (random8(2) == 0);
            
#if !INCLUDE_CURATED_PALETTES
            // Preserve the original Box shuffle when the expanded pool is disabled.
            static CRGBPalette16 boxPalettes[5] = {RainbowColors_p, LavaColors_p, ForestColors_p, OceanColors_p, PartyColors_p};
            static const char* boxPaletteNames[5] = {"Rainbow", "Lava", "Forest", "Ocean", "Party"};
#endif
            
            uint8_t &boxStep = isTestMode ? orderedBoxStep : shuffledBoxStep;
            if (motion == MOTION_STATIC) {
                if (shape == SHAPE_BOX) { 
                    sModeTracker = boxShaders[boxStep];
#if !INCLUDE_CURATED_PALETTES
                    if (boxStep == 0) {
                        for (int i = 4; i > 0; i--) {
                            int j = random8(i + 1);
                            CRGBPalette16 tempPal = boxPalettes[i]; boxPalettes[i] = boxPalettes[j]; boxPalettes[j] = tempPal;
                            const char* tempName = boxPaletteNames[i]; boxPaletteNames[i] = boxPaletteNames[j]; boxPaletteNames[j] = tempName;
                        }
                    }
#endif
                } else {
                    sModeTracker = boxShaders[random8(boxShaderCount)];
                }
            } else {
                if (allowSolid && random8(2) == 0) sModeTracker = MODE_SOLID;
                else {
                    sModeTracker = PaletteUtils::getRandomNonSolidShader();
                }
            }
            
            pal = PaletteUtils::getSmartPalette(sModeTracker, false,
                shape == SHAPE_BOX && rMode != RENDER_WIREFRAME);
            
            // ==========================================
            // The box palette enforcer
            // ==========================================
            if (shape == SHAPE_BOX) {
                if (sModeTracker == MODE_UNIFORM_CYCLE) { 
                    pal = RainbowColors_p; 
                    strcpy(PaletteUtils::getPaletteNameBuffer(), "Rainbow"); 
                }
                else if (sModeTracker == MODE_HIPHOTIC) {
                    strcpy(PaletteUtils::getPaletteNameBuffer(), "Hiphotic Native");
                }
                else if (sModeTracker == MODE_DISTORTION_WAVES) {
                    pal = PaletteUtils::getRandomOrganicPalette(rMode != RENDER_WIREFRAME, sModeTracker);
                }
                else if (sModeTracker != MODE_SOAP && sModeTracker != MODE_WAVING_CELL) {
#if INCLUDE_CURATED_PALETTES
                    pal = PaletteUtils::getRandomPalette(rMode != RENDER_WIREFRAME, sModeTracker);
#else
                    // The four original box brushes use the shuffled palettes.
                    const int palIndex = boxStep >= 1 && boxStep <= 4 ? boxStep - 1 : random8(5);
                    pal = boxPalettes[palIndex];
                    strcpy(PaletteUtils::getPaletteNameBuffer(), boxPaletteNames[palIndex]);
#endif
                }
                
                // Increment tracker after assignment is complete
                boxStep = (boxStep + 1) % boxShaderCount;
            } 
            else {
                if (sModeTracker == MODE_UNIFORM_CYCLE) { pal = RainbowColors_p; strcpy(PaletteUtils::getPaletteNameBuffer(), "Rainbow"); }
            }

            if (shape == SHAPE_OCTAHEDRON || shape == SHAPE_MERKABA || shape == SHAPE_CYLINDER || shape == SHAPE_HEMISPHERES || shape == SHAPE_HOURGLASS) {
                sModeTracker = MODE_SOLID; 
                if (shape == SHAPE_MERKABA && random8(2) == 0) { pal = CRGBPalette16(CRGB::White); strcpy(PaletteUtils::getPaletteNameBuffer(), "Solid White (Merkaba Symmetry)"); }
                else { pal = CRGBPalette16(CRGB::Gray); strcpy(PaletteUtils::getPaletteNameBuffer(), "Solid Gray (Dynamic Contrast)"); }
            }
        } else {
            if (isSelfManagedScene(concept)) {
                sModeTracker = MODE_SOLID;
                pal = PartyColors_p;
            } else if (concept == CONCEPT_SCENE_BRUSH_XOR) {
                if (random8(2) == 0) {
                    pal = RainbowColors_p;
                    PaletteUtils::describePalette("Rainbow", 11);
                } else {
                    pal = PartyColors_p;
                    PaletteUtils::describePalette("Party", 6);
                }
                sModeTracker = MODE_LINEAR_FLOW;
            } else if (concept == CONCEPT_SCENE_BRUSH_VORONOI) {
                // Stable, fully bright rainbow seed colors; only cells move.
                pal = RainbowColors_p;
                PaletteUtils::describePalette("Rainbow / fixed seed colors", 11);
                sModeTracker = MODE_SPATIAL_GRADIENT;
            } else if (concept == CONCEPT_SCENE_BOUNCING_BALLS) {
                sModeTracker = MODE_SPATIAL_GRADIENT;
                pal = PaletteUtils::getRandomPalette(false, sModeTracker);
            }
            else {
                // Ensure the required "No Solids" scenes are fully protected from random solid rolls
                bool allowSolid = (concept != CONCEPT_SCENE_HULA && concept != CONCEPT_SCENE_VERT_STREAMER && concept != CONCEPT_SCENE_TORNADO && concept != CONCEPT_SCENE_CHUNCHUN_SERP && !lissajousCard(concept) && concept != CONCEPT_SCENE_BPM_CHECKERBOARD) && (random8(100) < 25);
                
                if (concept == CONCEPT_SCENE_SADDLE || concept == CONCEPT_SCENE_SINE_WAVE || concept == CONCEPT_SCENE_ROLLING_BALL) {
                    if (allowSolid && random8(2) == 0) sModeTracker = MODE_SOLID;
                    else sModeTracker = PaletteUtils::getRandomNonSolidShader();
                } 
                else { 
                    if (allowSolid) sModeTracker = MODE_SOLID; 
                    else {
                        constexpr ShaderMode sceneFlow[] = {MODE_UNIFORM_CYCLE, MODE_LINEAR_FLOW,
                            MODE_NOISE_FIELD, MODE_SCATTER, MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL};
                        sModeTracker = sceneFlow[random8(sizeof(sceneFlow) / sizeof(sceneFlow[0]))];
                    }
                }
                
                if (concept == CONCEPT_SCENE_HULA || concept == CONCEPT_SCENE_CHUNCHUN_SERP ||
                    lissajousCard(concept)) {
                    pal = PaletteUtils::getRandomPalette(false, sModeTracker);
                }
                else if (concept == CONCEPT_SCENE_SINE_WAVE && sModeTracker == MODE_UNIFORM_CYCLE) {
                    // Owner: Uniform Cycle is a Rainbow cycle. Other palettes'
                    // dark stretches dimmed the whole sheet at once.
                    pal = RainbowColors_p;
                    PaletteUtils::describePalette("Rainbow", 11);
                }
                else if (concept == CONCEPT_SCENE_VERT_STREAMER || concept == CONCEPT_SCENE_SADDLE ||
                         concept == CONCEPT_SCENE_SINE_WAVE) {
                    pal = PaletteUtils::getSmartPalette(sModeTracker, true);
                }
                else if (sModeTracker == MODE_SOAP || sModeTracker == MODE_WAVING_CELL) {
                    pal = PaletteUtils::getSmartPalette(sModeTracker);
                }
                else if (concept == CONCEPT_SCENE_TORNADO || concept == CONCEPT_SCENE_LAVA_LAMP ||
                         concept == CONCEPT_SCENE_BPM_CHECKERBOARD) {
                    pal = PaletteUtils::getRandomOrganicPalette(
                        false, sModeTracker); // Satisfies "random palette no solids" requirement
                }
                else {
                    pal = PaletteUtils::getSmartPalette(sModeTracker);
                }
            }        
        }

#if CUBINA_WEB_REMOTE
        if (!isTestMode) remoteLook = kRemoteNoLook;
        // remotePlan applies it.
        if (remoteOwnPlanCard(concept)) remoteShown = {concept, motion, rMode, sModeTracker, -1};
        else remoteApplyLook(concept, motion, rMode, sModeTracker, pal);
#endif
        Detail::animationDurationHeld() = animationHoldUntilNext() || cardWaitsForNext(concept);
        animationSceneActive = true;
        animationSceneOrdered = isTestMode;
#if CUBINA_WEB_REMOTE
        {
            Detail::RemoteCard &card = Detail::remoteCard();
            card.active = true;
            card.startMs = SceneClock::wallMillis();
            card.durationMs = durationMs;
            // Words count times around instead of seconds: 0 on the pages.
            const bool words = billboardCard(concept) && concept != CONCEPT_SCENE_ICONS_CCW && concept != CONCEPT_SCENE_ICONS_CW;
            WebRemote::cardStarted(card.startMs, words ? 0 : durationMs);
        }
#endif
        // Finite shows (for example Rubiks) may return without a duration
        // loop. While held, repeat this same selected scene and its parameters.
        do {
            renderScene(concept, shape, motion, rMode, sModeTracker, pal, stretch, durationMs, isTestMode, currentStep, totalSteps);
        } while (TestDemo::playbackHeld() || Detail::animationDurationHeld());
        Detail::animationDurationHeld() = false;
        animationSceneActive = false;
#if CUBINA_WEB_REMOTE
        Detail::remoteCard().active = false;
#endif

#if CUBINA_WEB_REMOTE
        if (isTestMode) {
            remoteGoOn();
            return;
        }
#endif
        if (isTestMode) {
            const bool moreBoxTextures = concept == CONCEPT_SHAPE_BOX && orderedBoxStep != 0;
            const bool moreMotions = concept < NUM_SHAPES && states[concept].motionMask != 0;
            if (!moreBoxTextures && !moreMotions) {
                seqIndex += animationOrder() == PlaybackOrder::Descending ? -1 : 1;
            }
        }
    }
}
