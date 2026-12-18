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
#endif

// =========================================================================================
// ⚙️ INTERNAL ENGINE STATE & DICTIONARIES (Completely Hidden from main.cpp)
// =========================================================================================
namespace {
    const float SLOW_10 = 1.10f;
    const float SLOW_20 = 1.20f;
    const float SLOW_25 = 1.25f;
    const float SLOW_30 = 1.30f;
    const float SLOW_33 = 1.33f;
    const float SLOW_40 = 1.40f;
    const float SLOW_50 = 1.50f;

    #ifdef HARDWARE_BURNCUBE
        const float SCALE_MS   = 2.0f;  
        const float SCALE_RATE = 0.5f;  
    #else
        const float SCALE_MS   = 1.0f;  
        const float SCALE_RATE = 1.0f;  
    #endif

    const uint32_t SPEED_MOTION_STATIC          = (uint32_t)(25 * SCALE_MS); 
    const uint32_t SPEED_MOTION_EXPAND_COLLAPSE = (uint32_t)(50 * SCALE_MS); 
    const uint32_t SPEED_MOTION_SPRING          = (uint32_t)(50 * SCALE_MS); 
    const float    SPEED_MOTION_TUMBLING        = (1.0f * SCALE_RATE); 
    const float    SPEED_MOTION_SPINNING        = (2.2f * SCALE_RATE); 

    const uint32_t SPEED_SCENE_HINGE_DANCE      = (uint32_t)(22 * SCALE_MS);  
    const uint32_t SPEED_SCENE_SPLAT            = (uint32_t)(19 * SCALE_MS);  
    const uint32_t SPEED_SCENE_BOUNCE           = (uint32_t)(37 * SCALE_MS);  
    const float    SPEED_SCENE_SADDLE           = (2.33f * SCALE_RATE); 
    const float    SPEED_SCENE_SINE_WAVE        = (0.48f * SCALE_RATE);
    const float    SPEED_SCENE_RAIN             = (0.58f * SCALE_RATE); 
    const float    SPEED_SCENE_CYCLONE          = (0.60f * SCALE_RATE);
    const uint32_t SPEED_SCENE_VERT_STREAMER    = (uint32_t)(25 * SCALE_MS);   
    const float    SPEED_SCENE_TORNADO          = (2.0f * SCALE_RATE)/SLOW_25; 
    const float    SPEED_SCENE_HULA             = (2.33f * SCALE_RATE)/SLOW_25; 
    const float    SPEED_SCENE_RANDOM_FALL      = (0.8f * SCALE_RATE); 
    const uint32_t SPEED_SCENE_PIPES            = (uint32_t)(15 * SCALE_MS);   
    const uint32_t SPEED_SCENE_WILD_MOUSE       = (uint32_t)(25 * SCALE_MS);   
    const uint32_t SPEED_SCENE_WOBBLING_DISH    = (45.0f); //going to take a risk that we shouldn't slow down the wobbling dish to preserve the effect  
    const uint32_t SPEED_SCENE_HELIX            = (uint32_t)(50 * SCALE_MS);  
    const uint32_t SPEED_SCENE_FLYING_BOX       = (uint32_t)(25 * SCALE_MS);  
    const uint32_t SPEED_SCENE_MOVING_BOXES     = (uint32_t)(40 * SCALE_MS);  
    const uint32_t SPEED_SCENE_ROLLING_BALL     = (uint32_t)(25 * SCALE_MS);   
    const uint32_t SPEED_SCENE_BOUNCING_BALL    = (uint32_t)(25 * SCALE_MS);   
    const float    SPEED_SCENE_LAVA_LAMP        = (.125f * SCALE_RATE);

    const float   SPEED_SCENE_DNA_SPIRAL       = (0.85f * SCALE_RATE); 
    const uint8_t SPEED_SCENE_DRIFT_ROSE       = (uint8_t)(200 * SCALE_RATE);
    const uint8_t SPEED_SCENE_PINWHEEL_ARMS    = (uint8_t)(32 * SCALE_RATE);
    const uint8_t SPEED_SCENE_VECTOR_ARMS      = (uint8_t)(132 * SCALE_RATE);
    const uint8_t SPEED_SCENE_BPM_CHECKERBOARD = (uint8_t)(64 * SCALE_RATE);  
    const uint8_t SPEED_SCENE_COLOR_TWINKLES   = (uint8_t)(128 * SCALE_RATE); 
    const uint8_t SPEED_SCENE_CHUNCHUN         = (uint8_t)(128 * SCALE_RATE); 
    #ifndef HARDWARE_BURNCUBE
        const uint32_t SPEED_TEXT_ICONS         = (uint32_t)(95 * SCALE_MS);  
        const uint16_t TEXT_CYCLES              = 2;
    #else
        const uint32_t SPEED_TEXT_ICONS         = (uint32_t)(150);  
        // BurnCube (owner, 2026-12-14): one pass of each message, at the
        // slower scroll the big cube needs (~16-25 s instead of 31-51 s).
        const uint16_t TEXT_CYCLES              = 1;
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
        CONCEPT_SCENE_PS_SPRAY,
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
        // Trials and review (owner, 2026-12-17).
        CONCEPT_SCENE_JULIA_SHELL,
        CONCEPT_SCENE_SPLAT_QUICK, CONCEPT_SCENE_FLOATING_RINGS_08,
        CONCEPT_SCENE_TARTAN_HOLLOW, CONCEPT_SCENE_TARTAN_FADE, CONCEPT_SCENE_TARTAN,
        CONCEPT_SCENE_PASSING_PLANES_FADE,
        CONCEPT_SCENE_HINGE_DANCE_SMOOTH,
        CONCEPT_SCENE_SINE_WAVE_SMOOTH,
        CONCEPT_SCENE_DRIFT_ROSE_BRIGHTER, CONCEPT_SCENE_DNA_SPIRAL_BRIGHTER, CONCEPT_SCENE_BLACKHOLE_SMOOTH,
        CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH, CONCEPT_SCENE_CHUNCHUN_LISS_THICK,
        CONCEPT_SCENE_WOBBLING_DISH_SMOOTH, CONCEPT_SCENE_HELIX_SMOOTH,
        CONCEPT_COUNT
    };

    static const int NUM_SHAPES = 10;
    static const int TOTAL_CONCEPTS = CONCEPT_COUNT;

    // Ordered playback defaults to reading this list from the bottom up.
    // Concept IDs still index the rule and name tables and the shuffled deck.
    constexpr ConceptType orderedConcepts[] = {
        // Disabled auditions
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
        CONCEPT_SCENE_BLACKHOLE_SMOOTH, // Descending: right after Black Hole (trial).
        CONCEPT_SCENE_BLACKHOLE,
        CONCEPT_SCENE_PS_GALAXY,
        // Streamers
        CONCEPT_SCENE_PLASMA_ARMS,
        CONCEPT_SCENE_VECTOR_ARMS,
        CONCEPT_SCENE_DRIFT_ROSE_BRIGHTER, // Descending: right after Drift Rose (trial).
        CONCEPT_SCENE_DRIFT_ROSE,
        CONCEPT_SCENE_COMETS,
        CONCEPT_SCENE_PS_SPRAY,
        CONCEPT_SCENE_WILD_MOUSE,
        CONCEPT_SCENE_RECURSIVE_CUBE,
        CONCEPT_SCENE_PIPES,
        CONCEPT_SCENE_FLOATING_RINGS_08, // Descending: right after Floating Rings (trial).
        CONCEPT_SCENE_FLOATING_RINGS, // Descending: immediately after Hula.
        CONCEPT_SCENE_HULA,
        CONCEPT_SCENE_PS_GHOST_RIDER,
        CONCEPT_SCENE_CHUNCHUN_SERP,
        CONCEPT_SCENE_CHUNCHUN_LISS_THICK, // Descending: Liss, then Smooth, then Thick (trials).
        CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH,
        CONCEPT_SCENE_CHUNCHUN_LISSAJOUS,
        CONCEPT_SCENE_FIBONACCI, // After DNA Spiral in descending playback.
        CONCEPT_SCENE_DNA_SPIRAL_BRIGHTER, // Descending: right after DNA Spiral (trial).
        CONCEPT_SCENE_DNA_SPIRAL,
        CONCEPT_SCENE_HELIX_SMOOTH, // Descending: right after What The Helix (trial).
        CONCEPT_SCENE_HELIX,
        CONCEPT_SCENE_VERT_STREAMER,
        // Surfaces
        CONCEPT_SCENE_AURORA,
        CONCEPT_SCENE_WOBBLING_DISH_SMOOTH, // Descending: right after Wobbling Dish (trial).
        CONCEPT_SCENE_WOBBLING_DISH,
        CONCEPT_SCENE_FRACTAL_CAVERN,
        CONCEPT_SCENE_JULIA,
        CONCEPT_SCENE_JULIA_SHELL, // Descending: just before Julia (trial; Cavern stays after Julia).
        CONCEPT_SCENE_SINE_WAVE_SMOOTH, // Descending: right after Sine Wave Crisp, to compare.
        CONCEPT_SCENE_SINE_WAVE, // Crisp.
        CONCEPT_SCENE_SADDLE,
        // Planes
        // Descending: Tartan / Passing Planes, then the trials: Passing Planes
        // Fade, Tartan, Tartan Fade, Tartan Hollow.
        CONCEPT_SCENE_TARTAN_HOLLOW,
        CONCEPT_SCENE_TARTAN_FADE,
        CONCEPT_SCENE_TARTAN,
        CONCEPT_SCENE_PASSING_PLANES_FADE,
        CONCEPT_SCENE_TARTAN_OR_PASSING_PLANES,
        CONCEPT_SCENE_PLANE_TRAILS,
        CONCEPT_SCENE_SMASHING_PLANES,
        CONCEPT_SCENE_BOUNCE,
        CONCEPT_SCENE_SPLAT_QUICK, // Descending: right after Splat (trial).
        CONCEPT_SCENE_SPLAT,
        CONCEPT_SCENE_HINGE_DANCE_SMOOTH, // Descending: right after Hinge Dance Crisp, to compare.
        CONCEPT_SCENE_HINGE_DANCE, // Crisp.
        CONCEPT_SCENE_SHAPE_MORPH, // Descending: immediately after the Shapes group.
        // Shapes
        CONCEPT_SHAPE_HOURGLASS,
        CONCEPT_SHAPE_HEMISPHERES,
        CONCEPT_SHAPE_CYLINDER,
        CONCEPT_SHAPE_MERKABA,
        CONCEPT_SHAPE_OCTAHEDRON,
        CONCEPT_SHAPE_TETRAHEDRON,
        CONCEPT_SHAPE_SPHERE,
        CONCEPT_SHAPE_BOX,
        CONCEPT_SCENE_PALETTE_AUDITION,
        CONCEPT_SCENE_SPRING_SCULPTURE, // Retained, disabled.
        // Retained disabled audition.
        CONCEPT_SCENE_FRACTAL_SCULPTURE,
        // Head of the deck (owner, 2026-12-03): when enabled, the Current
        // Automated Palette Review must play first. Keep it last here, since
        // descending play starts from the end.
        CONCEPT_SCENE_PALETTE_REVIEW,
    };
    static_assert(sizeof(orderedConcepts) / sizeof(orderedConcepts[0]) == TOTAL_CONCEPTS,
                  "Ordered deck must contain every concept");

    constexpr bool lissajousCard(uint8_t concept) {
        return concept == CONCEPT_SCENE_CHUNCHUN_LISSAJOUS || concept == CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH ||
               concept == CONCEPT_SCENE_CHUNCHUN_LISS_THICK;
    }
    constexpr bool sineWaveCard(uint8_t concept) {
        return concept == CONCEPT_SCENE_SINE_WAVE || concept == CONCEPT_SCENE_SINE_WAVE_SMOOTH;
    }
    // Adjacent Crisp and Smooth twins, until the BurnCube decides (owner, 2026-12-18).
    constexpr bool crispSmoothCard(uint8_t concept) {
        return concept == CONCEPT_SCENE_HINGE_DANCE || concept == CONCEPT_SCENE_HINGE_DANCE_SMOOTH || sineWaveCard(concept);
    }

    // Watch cards: they stay until Next even when the deck advances by itself.
    // The Crisp and Smooth twins (owner, 2026-12-18) wait so the owner
    // remembers to compare them; not in the plain BurnCube build, which has no
    // Next button and would never leave them.
    constexpr bool cardWaitsForNext(uint8_t concept) {
        return concept == CONCEPT_SCENE_PALETTE_AUDITION || concept == CONCEPT_SCENE_PALETTE_REVIEW
#if !defined(HARDWARE_BURNCUBE) || CUBINA_WEB_REMOTE
            || crispSmoothCard(concept)
#endif
            ;
    }

    struct ShapeRule { bool enabled; uint8_t demoBoost; uint16_t allowedMotions; uint8_t allowedRenders; };
    struct SceneRule { bool enabled; uint8_t demoBoost; };

    // One shuffled Box slot for each texture in its full-volume rotation.
    constexpr ShaderMode boxShaders[] = {MODE_UNIFORM_CYCLE, MODE_LINEAR_FLOW,
        MODE_NOISE_FIELD, MODE_SCATTER, MODE_DISTANCE_FIELD, MODE_HIPHOTIC,
        MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL};
    constexpr uint8_t boxShaderCount = sizeof(boxShaders) / sizeof(boxShaders[0]);
    // Both cubes (owner, 2026-12-18): two more Box steps straight after the full
    // Waving Cell and in its palette, against glare and inner layers showing
    // through. Hollow: only the six faces, one bulb thick (1,352 of 4,096
    // bulbs). Dark Valleys: the full volume, its wave's low parts black
    // (Boxes::animateWavingCellValleys).
    constexpr uint8_t boxStepCount = boxShaderCount + 2;
    constexpr bool boxStepHollow(uint8_t step) { return step == boxShaderCount; }
    constexpr bool boxStepValleys(uint8_t step) { return step == boxShaderCount + 1; }
    constexpr ShaderMode boxStepShader(uint8_t step) {
        return step < boxShaderCount ? boxShaders[step] : MODE_WAVING_CELL;
    }
    inline const char *boxStepName(uint8_t step) {
        return boxStepHollow(step) ? "Waving Cell Hollow" : boxStepValleys(step) ? "Waving Cell Dark Valleys" :
               PaletteUtils::shaderName(boxStepShader(step));
    }

    const ShapeRule SHAPE_RULES[] = {
        /* BOX         */ { true,  boxStepCount, MASK_STATIC, MASK_SOLID },
        /* SPHERE      */ { true,  1, MASK_STATIC | MASK_EXPAND_COLLAPSE, MASK_SOLID  },
        /* OVOID       */ { false, 1, MASK_STATIC | MASK_EXPAND_COLLAPSE | MASK_TUMBLING, MASK_SOLID  },
        /* TETRAHEDRON */ { true, 1, MASK_EXPAND_COLLAPSE | MASK_TUMBLING, MASK_SOLID | MASK_WIREFRAME },
        /* OCTAHEDRON  */ { true, 1, MASK_SPINNING, MASK_SOLID },
        /* MERKABA     */ { true,  2, MASK_TUMBLING, MASK_SOLID },
        /* TORUS       */ { false, 1, MASK_TUMBLING | MASK_SPINNING, MASK_SOLID },
        /* CYLINDER    */ { true,  1, MASK_TUMBLING, MASK_SOLID },
        /* HEMISPHERES */ { true, 1, MASK_EXPAND_COLLAPSE | MASK_TUMBLING, MASK_SOLID },
        /* HOURGLASS   */ { true,  1, MASK_TUMBLING, MASK_SOLID }
    };

    const SceneRule SCENE_RULES[] = {
        /* Hinge Crisp  */ { true,  1 }, /* Plane Splat  */ { true,  2 }, /* Plane Bounce */ { true,  2 },
        /* Saddle       */ { true,  1 }, /* Sine Crisp   */ { true,  2 }, /* Rain         */ { true,  1 },
        /* Cyclone      */ { true,  2 }, /* Vert Stream  */ { true,  1 }, /* Tornado      */ { true,  1 },
        /* Hula         */ { true,  1 }, /* Random Fall  */ { true,  1 },
        /* Vert Pipes   */ { true,  1 }, /* Wild Mouse   */ { true,  1 },
        /* Wobbling Dish*/ { true,  1 }, /* Helix        */ { true,  1 }, /* Flying Box   */ { true,  2 },
        /* Moving Boxes */ { true,  2 }, /* Rolling Ball */ { true,  1 },
        /* DNA Spiral   */ { true,  1 }, /* Drift Rose   */ { true,  1 }, /* Twinkles */     { true,  1 }, /* Vector Arms  */ { true,  1 },
        /* Chunchun S   */ { true,  1 }, /* Chunchun L   */ { true,  1 }, /* BPM Checker  */ { true,  1 }, /* Bounce Ballsz*/ { true,  1 },
        /* Text FYB     */ { true,  1 }, /* Icons CCW    */ { false,  1 }, /* Icons CW     */ { true,  2},
        /* Text Pizza   */ { true,  1 }, /* Text Cubina  */ { true,  1 }, /* Text Just Y. */ { true,  1 },
        /* Text F Yeah  */ { true,  1 }, /* Text Israel  */ { false, 1 }, /* Rubiks       */ { true,  1 },
        /* Tetris       */ { true,  1 }, /* Julia */ { true, 1 }, /* Atomic Orbits */ { true, 1 },
        /* Tartan / Passing Planes */ { true, 1 },
        /* Comets */ { true, 1 },
        /* Plane Trails */ { true, 1 },
        /* Noise Clouds */ { false, 1 }, /* Meteor 3D */ { false, 1 },
        /* Smashing Planes */ { true, 1 }, /* PS Impact */ { true, 1 },
        /* PS Ghost Rider */ { true, 1 },
        /* PS Box */ { true, 1 },
        /* Atom Smasher */ { true, 1 }, /* Fireworks */ { true, 1 },
        /* Lava Lamp */ { true, 2 },
        /* PS Spray */ { false, 1 }, // Owner, 2026-12-17: disabled, a mess at both sizes.
        /* The Matrix */ { true, 1 },
        /* PS Attractor */ { true, 1 }, /* PS Waterfall */ { true, 1 },
        /* PS Volcano */ { true, 1 }, /* PS Fire */ { true, 1 },
        /* Pinwheel Arms */ { true, 1 },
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
        /* Recursive Cube */ { true, 1 },
        /* Fibonacci Scaffold */ { true, 1 },
        /* Coprime Weave */ { true, 1 },
        /* Prime Symmetry */ { true, 1 },
        /* XOR */ { true, 1 }, /* Voronoi */ { true, 1 }, /* Kaleidoscope */ { true, 1 },
        /* Floating Rings */ { true, 1 },
        /* Shape Morph */ { true, 1 },
        /* Spring Sculpture */ { false, 1 }, // Retained; owner ended audition.
        /* Vapor Burst / Reform */ { true, 1 },
        /* Julia Shell */ { true, 1 }, // Trial (owner, 2026-12-17).
        /* Splat Quick */ { true, 1 }, // Trial (owner, 2026-12-17).
        /* Floating Rings 0.8 */ { true, 1 }, // Trial (owner, 2026-12-17).
        /* Tartan Hollow */ { true, 1 }, // Trial (owner, 2026-12-18).
        /* Tartan Fade */ { true, 1 }, // Trial (owner, 2026-12-18).
        /* Tartan */ { true, 1 }, // Always Tartan, to compare with the trials (owner, 2026-12-18).
        /* Passing Planes Fade */ { true, 1 }, // Trial (owner, 2026-12-18).
        /* Hinge Dance Smooth */ { true, 1 }, // Anti-aliased twin of Hinge Dance Crisp (owner, 2026-12-18).
        /* Sine Wave Smooth */ { true, 1 }, // Anti-aliased twin of Sine Wave Crisp (owner, 2026-12-18).
        /* Drift Rose Brighter */ { true, 1 }, /* DNA Spiral Brighter */ { true, 1 }, // Trials (owner, 2026-12-18).
        /* Black Hole Smooth */ { true, 1 }, /* Chunchun L Smooth */ { true, 1 }, /* Chunchun L Thick */ { true, 1 },
        /* Wobbling Dish Smooth */ { true, 1 }, /* What The Helix Smooth */ { true, 1 }, // Trials (owner, 2026-12-18).
    };

    static const char* sceneNames[] = {
        "Box", "Sphere", "Ovoid", "Tetrahedron", "Octahedron", "Merkaba", "Torus", "Cylinder", "Hemispheres", "Opposing Cones",
        "Hinge Dance Crisp", "Splat", "Bounce", "Saddle", "Sine Wave Crisp", "Rain", "Cyclone", "Vert Streamer", "Tornado", "Hula", 
        "Random Fall", "Pipes", "Wild Mouse", "Wobbling Dish", "What The Helix",
        "Flying Box", "Moving Boxes", "Rolling Ball", "DNA Spiral", "Drift Rose 3D",
        "Color Twinkles", "Vector Arms", "Chunchun (Serp)", "Chunchun (Liss)", "BPM Volumetric", "Bouncing Balls",
        "Text: FYB", "Icons: CCW", "Icons: CW", "Text: Pizza", "Text: Cubina", "Text: Just Yes", "Text: F Yeah", "Text: Israel", 
        "Rubiks Cube", "Tetris", "Julia 3D", "Atomic Orbits",
        "Tartan / Passing Planes",
        "Comets", "Plane Trails",
        "Noise Clouds", "Meteor 3D",
        "Smashing Planes", "PS Impact",
        "PS Ghost Rider", "PS Box",
        "Atom Smasher", "Fireworks",
        "Lava Lamp",
        "PS Spray",
        "The Matrix",
        "PS Attractor", "PS Waterfall",
        "PS Volcano", "PS Fire", "Pinwheel Arms",
        "Eye of Sauron", "Black Hole", "PS Galaxy", "Bouncing Ball",
        "Plasma Arms", "Aurora", "Palette Audition", "Current Automated Palette Review", "Fractal Cavern", "Fractal Sculpture",
        "Recursive Cube", "Fibonacci Scaffold", "Coprime Weave", "Prime Symmetry",
        "Box: XOR Lattice", "Voronoi", "Kaleidoscope", "Floating Rings", "Shape Morph", "Spring Sculpture", "Vapor Burst / Reform",
        "Julia Shell", "Splat Quick", "Floating Rings 0.8",
        "Tartan Hollow", "Tartan Fade", "Tartan", "Passing Planes Fade",
        "Hinge Dance Smooth", "Sine Wave Smooth",
        "Drift Rose Brighter", "DNA Spiral Brighter", "Black Hole Smooth",
        "Chunchun (Liss) Smooth", "Chunchun (Liss) Thick", "Wobbling Dish Smooth",
        "What The Helix Smooth"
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
#if INCLUDE_WLED_PALETTES
    size_t paletteAuditionIndex = 0;
#endif
    uint8_t shuffledBoxStep = 0;
    uint8_t playingBoxStep = 0;     // The Box step on the cube now.
    int16_t wavingCellPalette = -1; // The full card's last palette ID, for hollow and dark valleys.

    // Only playback state lives here. Rendering, durations and weighted normal
    // deck membership below remain unchanged. Audio has a separate index bag.
    bool animationSceneActive = false;
    bool animationSceneOrdered = false;

#if CUBINA_WEB_REMOTE
    // Phone remote: the cards played, like a browser's history. One entry per
    // CARD (owner, 2026-12-18): its motions and Box textures are versions that
    // Remix steps through, not extra Next presses. An entry holds the deck
    // state from before the card consumed its version, and the random seed, so
    // going back shows the same version with the same opening choices.
    // The shader and color chosen with the page's arrows (-1 = as rolled).
    // Colors: a palette ID, kRemoteSolid + n, or kRemotePair + n.
    struct RemoteLook { int8_t shader; int16_t color; };
    constexpr int16_t kRemoteSolid = 300, kRemotePair = 400;
    constexpr RemoteLook kRemoteNoLook = {-1, -1};
    struct RemoteCardState { int16_t seqIndex; uint8_t boxStep; uint16_t motionMask; uint16_t seed;
                             int8_t picks[WebRemote::kVariantLines]; RemoteLook look; };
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
                case MOTION_STATIC: return "SPEED_MOTION_STATIC";
                case MOTION_EXPAND_COLLAPSE: return "SPEED_MOTION_EXPAND_COLLAPSE";
                case MOTION_SPRING: return "SPEED_MOTION_SPRING";
                case MOTION_TUMBLING: return "SPEED_MOTION_TUMBLING";
                default: return concept == CONCEPT_SHAPE_OCTAHEDRON ?
                    "SPEED_MOTION_SPINNING (x0.5 for Octahedron)" : "SPEED_MOTION_SPINNING";
            }
        }
        switch (concept) {
#define REMOTE_SPEED(c) case CONCEPT_SCENE_##c: return "SPEED_SCENE_" #c;
            case CONCEPT_SCENE_HINGE_DANCE_SMOOTH:
            REMOTE_SPEED(HINGE_DANCE) REMOTE_SPEED(SPLAT) REMOTE_SPEED(BOUNCE)
            REMOTE_SPEED(SADDLE) REMOTE_SPEED(RAIN)
            case CONCEPT_SCENE_SINE_WAVE_SMOOTH: REMOTE_SPEED(SINE_WAVE)
            REMOTE_SPEED(CYCLONE) REMOTE_SPEED(VERT_STREAMER) REMOTE_SPEED(TORNADO)
            REMOTE_SPEED(HULA) REMOTE_SPEED(RANDOM_FALL) REMOTE_SPEED(PIPES)
            REMOTE_SPEED(WILD_MOUSE)
            case CONCEPT_SCENE_WOBBLING_DISH_SMOOTH: REMOTE_SPEED(WOBBLING_DISH)
            case CONCEPT_SCENE_HELIX_SMOOTH: REMOTE_SPEED(HELIX)
            REMOTE_SPEED(FLYING_BOX) REMOTE_SPEED(MOVING_BOXES) REMOTE_SPEED(ROLLING_BALL)
            REMOTE_SPEED(BOUNCING_BALL) REMOTE_SPEED(LAVA_LAMP)
            case CONCEPT_SCENE_DNA_SPIRAL_BRIGHTER: REMOTE_SPEED(DNA_SPIRAL)
            case CONCEPT_SCENE_DRIFT_ROSE_BRIGHTER: REMOTE_SPEED(DRIFT_ROSE)
            REMOTE_SPEED(COLOR_TWINKLES) REMOTE_SPEED(VECTOR_ARMS)
            REMOTE_SPEED(BPM_CHECKERBOARD) REMOTE_SPEED(PINWHEEL_ARMS)
#undef REMOTE_SPEED
            case CONCEPT_SCENE_CHUNCHUN_SERP:
            case CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH:
            case CONCEPT_SCENE_CHUNCHUN_LISS_THICK:
            case CONCEPT_SCENE_CHUNCHUN_LISSAJOUS: return "SPEED_SCENE_CHUNCHUN";
            case CONCEPT_SCENE_JULIA: return "Julia call: 40 * SCALE_MS";
            default:
                if (concept >= CONCEPT_SCENE_TEXT_FYB && concept <= CONCEPT_SCENE_TEXT_ISRAEL)
                    return "SPEED_TEXT_ICONS";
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
            snprintf(out, size, "Box · %s", boxStepName(playingBoxStep));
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
            case CONCEPT_SCENE_SPLAT_QUICK: name = "Plane Splat Quick"; break;
            case CONCEPT_SCENE_FLOATING_RINGS_08: name = "Floating Rings 0.8 (thicker)"; break;
            case CONCEPT_SCENE_VERT_STREAMER: name = "Vertical Streamer"; break;
            case CONCEPT_SCENE_CHUNCHUN_SERP: name = "Chunchun · Serpentine"; break;
            case CONCEPT_SCENE_CHUNCHUN_LISSAJOUS: name = "Chunchun · Lissajous"; break;
            case CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH: name = "Chunchun · Lissajous Smooth"; break;
            case CONCEPT_SCENE_CHUNCHUN_LISS_THICK: name = "Chunchun · Lissajous Thick"; break;
            case CONCEPT_SCENE_BPM_CHECKERBOARD: name = "BPM Volumetric · Checkerboard"; break;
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
        char list[200] = "";
        int selected = -1, count = 0;
        const auto add = [&](const char *name, bool playing) {
            const size_t used = strlen(list);
            snprintf(list + used, sizeof(list) - used, "%s%s", count ? "|" : "", name);
            if (playing) selected = count;
            ++count;
        };
        if (concept == CONCEPT_SHAPE_BOX) {
            for (uint8_t i = 0; i < boxStepCount; ++i)
                add(boxStepName(i), i == playingBoxStep);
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
    struct RemoteShown { uint8_t concept, motion; RenderMode rMode; ShaderMode shader; int16_t color; };
    RemoteShown remoteShown = {0, 0, RENDER_SOLID, MODE_SOLID, -1};
    constexpr uint8_t kRemoteMaxColors = 64;

    const struct { const char *name; CRGB color; } kRemoteSolids[] = {
        {"Red", CRGB(255, 0, 0)}, {"Orange", CRGB(255, 128, 0)}, {"Yellow", CRGB(255, 255, 0)},
        {"Green", CRGB(0, 255, 0)}, {"Blue", CRGB(0, 0, 255)}, {"Indigo", CRGB(75, 0, 255)},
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
        return concept == CONCEPT_SCENE_WOBBLING_DISH || concept == CONCEPT_SCENE_WOBBLING_DISH_SMOOTH ||
               concept == CONCEPT_SCENE_HELIX || concept == CONCEPT_SCENE_HELIX_SMOOTH;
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
        return concept == CONCEPT_SCENE_HINGE_DANCE || concept == CONCEPT_SCENE_HINGE_DANCE_SMOOTH ||
               concept == CONCEPT_SCENE_SPLAT ||
               concept == CONCEPT_SCENE_SPLAT_QUICK || concept == CONCEPT_SCENE_FLYING_BOX;
    }

    // What the page says where the serial log says "Internal". The effect's
    // own report (remoteLogged, remotePlan) then fills in the live ones.
    void remoteDescribe(uint8_t concept, const char *&shader, const char *&color, const char *&detail) {
        if (crispSmoothCard(concept)) detail = "Compare Crisp and Smooth, then tap Next";
        if (remotePartsLabel(concept)) {
            shader = concept == CONCEPT_SCENE_WILD_MOUSE ? "Linear Flow" : "Each object picks its own";
            color = concept == CONCEPT_SCENE_WILD_MOUSE ? "Each mouse picks its own, listed below" : "Listed below";
            return;
        }
        if (remoteOneLookAtATime(concept)) {
            shader = color = "Choosing"; // remoteLogged fills these in at each move.
            detail = crispSmoothCard(concept) ? "New look every move. Compare Crisp and Smooth, then tap Next"
                                               : "Picks a new look every move";
            return;
        }
        if (remotePaletteOnlyCard(concept) && concept != CONCEPT_SCENE_BOUNCING_BALLS) shader = "Fixed: the palette moves with the shape";
        if (!strcmp(shader, "Internal")) shader = "Fixed design";
        switch (concept) {
            case CONCEPT_SCENE_SHAPE_MORPH: color = "Choosing"; break; // remoteLogged
            case CONCEPT_SCENE_FIREWORKS: shader = "Each burst picks its own"; color = "Solid, palette or rainbow"; break;
            case CONCEPT_SCENE_FLOATING_RINGS_08: color = "Rainbow / gentle hue drift"; break;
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
        return concept < NUM_SHAPES || sineWaveCard(concept);
    }

    // The shaders the deck itself may roll for this card.
    uint8_t remoteShaders(uint8_t concept, uint8_t motion, RenderMode rMode, ShaderMode *out) {
        uint8_t count = 0;
        const bool box = concept == CONCEPT_SHAPE_BOX;
        const bool still = concept < NUM_SHAPES && motion == MOTION_STATIC;
        if (box || concept == CONCEPT_SHAPE_SPHERE || concept == CONCEPT_SHAPE_TETRAHEDRON) {
            if (box || still) {
                static_assert(boxStepCount <= SHADER_MODE_COUNT, "Callers' lists hold SHADER_MODE_COUNT");
                for (uint8_t i = 0; i < (box ? boxStepCount : boxShaderCount); ++i) out[count++] = boxStepShader(i);
                return count;
            }
        } else if (concept == CONCEPT_SCENE_RAIN || concept == CONCEPT_SCENE_CYCLONE) {
            for (ShaderMode mode : {MODE_SOLID, MODE_UNIFORM_CYCLE, MODE_LINEAR_FLOW, MODE_NOISE_FIELD,
                                    MODE_SCATTER, MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL}) out[count++] = mode;
            return count;
        } else if (concept != CONCEPT_SCENE_SADDLE && !sineWaveCard(concept) &&
                   concept != CONCEPT_SCENE_ROLLING_BALL && !remoteOwnPlanCard(concept)) return 0;
        for (uint8_t mode = rMode == RENDER_WIREFRAME || concept == CONCEPT_SCENE_HELIX ||
                            concept == CONCEPT_SCENE_HELIX_SMOOTH ? MODE_UNIFORM_CYCLE : MODE_SOLID;
             mode < SHADER_MODE_COUNT; ++mode) out[count++] = ShaderMode(mode);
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
        if (concept == CONCEPT_SCENE_BRUSH_XOR) { out[0] = 6; out[1] = 11; return 2; }
        ShaderMode modes[SHADER_MODE_COUNT];
        if (remotePaletteOnlyCard(concept)) shader = MODE_LINEAR_FLOW; // Blocks nothing.
        else if (!remoteShaders(concept, MOTION_STATIC, RENDER_SOLID, modes)) return 0;
        const bool fullPool = concept == CONCEPT_SCENE_SADDLE || sineWaveCard(concept) ||
                              remoteOwnPlanCard(concept);
        if (shader == MODE_HIPHOTIC || (shader == MODE_UNIFORM_CYCLE && remoteRainbowCycle(concept))) return 0;
        if (shader == MODE_WAVING_CELL) { out[0] = 6; out[1] = 11; return 2; }
        if (shader == MODE_SOLID || (shader == MODE_SPATIAL_GRADIENT && !fullPool)) {
            for (uint8_t i = 0; i < sizeof(kRemoteSolids) / sizeof(kRemoteSolids[0]); ++i) out[count++] = kRemoteSolid + i;
            return count;
        }
#if INCLUDE_WLED_PALETTES
        static_assert(WledPalettes::count <= kRemoteMaxColors, "Room for every palette");
        for (const auto &entry : WledPalettes::entries) {
            if (entry.isDarkPalette && concept != CONCEPT_SHAPE_BOX) continue;
            if (!PaletteUtils::paletteBlockedFor(shader, entry.id)) out[count++] = entry.id;
        }
#endif
        return count;
    }

    template <typename T, typename V>
    int remoteIndexOf(const T *list, uint8_t count, V value) {
        for (uint8_t i = 0; i < count; ++i) if (int(list[i]) == int(value)) return i;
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
#if INCLUDE_WLED_PALETTES
        for (const auto &entry : WledPalettes::entries) {
            if (entry.id != color) continue;
            PaletteUtils::describePalette(entry.name, entry.id);
            return WledPalettes::load(entry);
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
            return;
        }
        const int want = remoteLook.color - kRemotePair;
        if (want >= 0 && want < count) remoteForceRoll(count, uint8_t(want));
        const uint8_t pair = remotePeekRoll(count);
        remoteShown.color = kRemotePair + pair;
        PaletteUtils::describePalette(pairs[pair].name);
    }

    // Which of remoteShaders() is playing. Box lists its steps, and the three
    // Waving Cells share one shader.
    int remoteShaderIndex(const ShaderMode *shaders, uint8_t count) {
        if (remoteShown.concept == CONCEPT_SHAPE_BOX) return playingBoxStep;
        return remoteIndexOf(shaders, count, remoteShown.shader);
    }

    void remotePublishLook() {
        ShaderMode shaders[SHADER_MODE_COUNT];
        int16_t colors[kRemoteMaxColors];
        const uint8_t shaderCount = remoteShaders(remoteShown.concept, remoteShown.motion, remoteShown.rMode, shaders);
        const uint8_t colorCount = remoteColors(remoteShown.concept, remoteShown.shader, colors);
        WebRemote::publishLook(remoteShaderIndex(shaders, shaderCount), shaderCount,
                               remoteIndexOf(colors, colorCount, remoteShown.color), colorCount);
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
            seqIndex = remoteNeighbor(seqIndex, direction);
        }
    }
#endif

    uint16_t pickNormalDeckIndex(uint16_t limit) {
        // Keep FastLED's existing random generator for the normal decks.
        // A full 256-entry deck needs the unbounded byte form at that bound.
        return limit == 256 ? random8() : random8(uint8_t(limit));
    }

    bool isSelfManagedScene(uint8_t concept) {
        // These scenes receive materials from the deck. Do not let the broad
        // legacy "IDs after text" rule bypass their centralized palette routing.
        if (concept == CONCEPT_SCENE_BRUSH_XOR ||
            concept == CONCEPT_SCENE_BRUSH_VORONOI || sineWaveCard(concept) || lissajousCard(concept)) return false;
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
        const float spinSpeed = shape == SHAPE_OCTAHEDRON ? SPEED_MOTION_SPINNING * 0.5f : SPEED_MOTION_SPINNING;

        if (concept < NUM_SHAPES) {
            if (motion == MOTION_TUMBLING && (shape == SHAPE_OVOID || shape == SHAPE_CYLINDER || shape == SHAPE_TETRAHEDRON)) rMode = RENDER_SOLID;
            if (motion == MOTION_TUMBLING && shape == SHAPE_BOX) { rMode = RENDER_SOLID; stretch = false; }
        }

        bool rockingSineWave = sineWaveCard(concept) && random8(3) == 0;
        const bool tartanOrPassingPlanes = concept == CONCEPT_SCENE_TARTAN_OR_PASSING_PLANES;
        bool useTartan = tartanOrPassingPlanes && random8(2) == 0;
#if CUBINA_WEB_REMOTE
        if (sineWaveCard(concept)) rockingSineWave = remoteRoll(0, 2, rockingSineWave) == 1;
        if (tartanOrPassingPlanes) useTartan = remoteRoll(0, 2, useTartan ? 0 : 1) == 0;
#endif
        const char* sceneName = sceneNames[concept];
#if CUBINA_WEB_REMOTE
        remoteSettlePair(concept, pal);
#endif
        if (tartanOrPassingPlanes) sceneName = useTartan ? "Tartan" : "Passing Planes";
        const bool isSelfManaged = isSelfManagedScene(concept);
        const char* displayShader = isSelfManaged ? "Internal" : PaletteUtils::shaderName(sModeTracker);
        if (concept == CONCEPT_SHAPE_BOX) displayShader = boxStepName(playingBoxStep);
        const char* displayColor = isSelfManaged ? "Per-object choices follow" : (sModeTracker == MODE_HIPHOTIC ? "N/A" : PaletteUtils::getPaletteNameBuffer());
#if INCLUDE_WLED_PALETTES
        const auto *paletteAudition = concept == CONCEPT_SCENE_PALETTE_AUDITION
            ? &WledPalettes::entries[paletteAuditionIndex] : nullptr;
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
                displayShader=TextureStudies::name(TextureStudies::Brush(concept-CONCEPT_SCENE_BRUSH_XOR));break;
            case CONCEPT_SCENE_KALEIDOSCOPE:
                displayShader="Expanding nested contours";displayColor="Rainbow / filled intersections";break;
            case CONCEPT_SCENE_SPRING_SCULPTURE:
                displayShader="Fast face-to-face spring";displayColor="Rainbow fixed along coil";break;
            case CONCEPT_SCENE_VAPOR_BURST:
                displayShader="Independent ballistic sparks";displayColor="Carried rainbow / burst and reform";break;
            case CONCEPT_SCENE_SHAPE_MORPH:
                displayShader="Continuous geometric morph";displayColor="Per-form static gradient or solid (choices follow)";break;
            case CONCEPT_SCENE_FLOATING_RINGS:
                displayShader="Three torus surfaces";displayColor="Rainbow / gentle hue drift";break;
            case CONCEPT_SCENE_PINWHEEL_ARMS: displayColor = "Rainbow / paired arms cycling"; break;
            case CONCEPT_SCENE_PS_BOX: displayColor = "C9 New (ID 53) per ball / 250ms fade"; break;
            case CONCEPT_SCENE_PS_WATERFALL: displayColor = "Ocean (ID 9) / four face copies"; break;
            case CONCEPT_SCENE_PS_GHOST_RIDER: displayColor = "Rainbow (ID 11) / age and hue cycle / white head"; break;
            case CONCEPT_SCENE_PS_GALAXY: displayColor = "Rainbow (ID 11) / spiral color sweep"; break;
            case CONCEPT_SCENE_PS_SPRAY: displayColor = "Party (ID 6) / hue advances at emission"; break;
            case CONCEPT_SCENE_PS_ATTRACTOR: displayColor = "Rainbow (ID 11) / spatial and age wave"; break;
            case CONCEPT_SCENE_PS_VOLCANO: displayColor = "Red / Orange Red / Orange / Yellow by age"; break;
            case CONCEPT_SCENE_ATOMIC_ORBITS: displayColor = "Rainbow (ID 11) rings / cycling HSV nucleus"; break;
            case CONCEPT_SCENE_JULIA: displayColor = "Canonical ROYGBIV / 4s hold + 2s transition"; break;
            case CONCEPT_SCENE_JULIA_SHELL: displayColor = "Canonical ROYGBIV from red / shell bands 6-8"; break;
            case CONCEPT_SCENE_TARTAN_FADE: displayColor = "Rainbow / soft stripes fading toward the middle"; break;
            case CONCEPT_SCENE_PASSING_PLANES_FADE: displayColor = "Curated mix recipe follows"; break;
            case CONCEPT_SCENE_TARTAN: displayColor = "Rainbow (ID 11)"; break;
            case CONCEPT_SCENE_TARTAN_HOLLOW: displayColor = "Rainbow / soft stripes on the faces, black inside"; break;
            case CONCEPT_SCENE_AURORA: displayColor = "Green / Pink / Teal / Violet by altitude"; break;
            case CONCEPT_SCENE_COMETS: displayColor = "Rainbow (ID 11) / fading trails"; break;
            case CONCEPT_SCENE_PLANE_TRAILS: displayColor = "Rainbow (ID 11) / fading lanes"; break;
            case CONCEPT_SCENE_DNA_SPIRAL_BRIGHTER:
            case CONCEPT_SCENE_DRIFT_ROSE_BRIGHTER: displayColor = "Rainbow (ID 11) / full value"; break;
            case CONCEPT_SCENE_BLACKHOLE_SMOOTH: displayColor = "Rainbow Linear Flow, full value / white center"; break;
            case CONCEPT_SCENE_DNA_SPIRAL: displayColor = "Rainbow (ID 11)"; break;
            case CONCEPT_SCENE_DRIFT_ROSE: displayColor = "Rainbow (ID 11)"; break;
            case CONCEPT_SCENE_VECTOR_ARMS: displayColor = "Rainbow (ID 11)"; break;
            case CONCEPT_SCENE_PLASMA_ARMS: displayColor = "Rainbow (ID 11)"; break;
            case CONCEPT_SCENE_BLACKHOLE: displayColor = "Rainbow Linear Flow / white center"; break;
            case CONCEPT_SCENE_COLOR_TWINKLES: displayColor = "Rainbow (ID 11) / random swatches"; break;
            case CONCEPT_SCENE_RANDOM_FALL: displayColor = "Blue to Red by height"; break;
            case CONCEPT_SCENE_PIPES: displayColor = "Cycling HSV / common hue"; break;
            case CONCEPT_SCENE_ATOM_SMASHER: displayColor = "Two random HSV atoms / Party sparks / white-hot highlights"; break;
            case CONCEPT_SCENE_FIREWORKS: displayColor = "Burst color choices follow"; break;
            default: break;
        }
        switch (concept) {
            case CONCEPT_SCENE_HULA:
            case CONCEPT_SCENE_TORNADO:
            case CONCEPT_SCENE_CHUNCHUN_SERP:
            case CONCEPT_SCENE_CHUNCHUN_LISSAJOUS:
            case CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH:
            case CONCEPT_SCENE_CHUNCHUN_LISS_THICK:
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
            if (motion == MOTION_STATIC) sprintf(speedBuf, "%u ms", SPEED_MOTION_STATIC);
            else if (motion == MOTION_EXPAND_COLLAPSE) sprintf(speedBuf, "%u ms", SPEED_MOTION_EXPAND_COLLAPSE);
            else if (motion == MOTION_SPRING) sprintf(speedBuf, "%u ms", SPEED_MOTION_SPRING);
            else if (motion == MOTION_TUMBLING) sprintf(speedBuf, "%.2f RPS", SPEED_MOTION_TUMBLING);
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
#if INCLUDE_WLED_PALETTES
        else if (paletteAudition) {
            Serial.printf("Palette audition [%02u/%02u] | ID %02u | %s | Full Box / Linear Flow\n",
                          unsigned(paletteAuditionIndex + 1), unsigned(WledPalettes::count),
                          unsigned(paletteAudition->id), paletteAudition->name);
        }
#endif
        else {
            if (concept == CONCEPT_SCENE_HINGE_DANCE || concept == CONCEPT_SCENE_HINGE_DANCE_SMOOTH) sprintf(speedBuf, "%u ms", SPEED_SCENE_HINGE_DANCE);
            else if (concept == CONCEPT_SCENE_SPLAT || concept == CONCEPT_SCENE_SPLAT_QUICK) sprintf(speedBuf, "%u ms", SPEED_SCENE_SPLAT);
            else if (concept == CONCEPT_SCENE_BOUNCE) sprintf(speedBuf, "%u ms", SPEED_SCENE_BOUNCE);
            else if (concept == CONCEPT_SCENE_SADDLE) sprintf(speedBuf, "%.2f step", SPEED_SCENE_SADDLE);
            else if (sineWaveCard(concept)) sprintf(speedBuf, "%.2f phase", SPEED_SCENE_SINE_WAVE);
            else if (concept == CONCEPT_SCENE_RAIN) sprintf(speedBuf, "%.2f vel", SPEED_SCENE_RAIN);
            else if (concept == CONCEPT_SCENE_CYCLONE) sprintf(speedBuf, "%.2f RPS", SPEED_SCENE_CYCLONE);
            else if (concept == CONCEPT_SCENE_VERT_STREAMER) sprintf(speedBuf, "%u ms", SPEED_SCENE_VERT_STREAMER);
            else if (concept == CONCEPT_SCENE_TORNADO) sprintf(speedBuf, "%.2f RPS", SPEED_SCENE_TORNADO);
            else if (concept == CONCEPT_SCENE_HULA) sprintf(speedBuf, "%.2f RPS", SPEED_SCENE_HULA);
            else if (concept == CONCEPT_SCENE_RANDOM_FALL) sprintf(speedBuf, "%.2f vel", SPEED_SCENE_RANDOM_FALL);
            else if (concept == CONCEPT_SCENE_FIREWORKS) sprintf(speedBuf, "Self-Timed");
            else if (concept == CONCEPT_SCENE_PIPES) sprintf(speedBuf, "%u ms", SPEED_SCENE_PIPES);
            else if (concept == CONCEPT_SCENE_WILD_MOUSE) sprintf(speedBuf, "%u ms", SPEED_SCENE_WILD_MOUSE);
            else if (concept == CONCEPT_SCENE_ATOM_SMASHER) sprintf(speedBuf, "Self-Timed");
            // This speed is stored as an integer. printf's %f requires a
            // double argument; supplying the integer was undefined behavior.
            else if (concept == CONCEPT_SCENE_WOBBLING_DISH || concept == CONCEPT_SCENE_WOBBLING_DISH_SMOOTH) snprintf(speedBuf, sizeof(speedBuf), "%.2f RPM", static_cast<double>(SPEED_SCENE_WOBBLING_DISH));
            else if (concept == CONCEPT_SCENE_HELIX || concept == CONCEPT_SCENE_HELIX_SMOOTH) sprintf(speedBuf, "%u ms", SPEED_SCENE_HELIX);
            else if (concept == CONCEPT_SCENE_FLYING_BOX) sprintf(speedBuf, "%u ms", SPEED_SCENE_FLYING_BOX);
            else if (concept == CONCEPT_SCENE_MOVING_BOXES) sprintf(speedBuf, "%u ms", SPEED_SCENE_MOVING_BOXES);
            else if (concept == CONCEPT_SCENE_ROLLING_BALL) sprintf(speedBuf, "%u ms", SPEED_SCENE_ROLLING_BALL);
            else if (concept == CONCEPT_SCENE_BOUNCING_BALL) sprintf(speedBuf, "%u ms", SPEED_SCENE_BOUNCING_BALL);
            else if (concept == CONCEPT_SCENE_LAVA_LAMP) sprintf(speedBuf, "%.2fx", SPEED_SCENE_LAVA_LAMP);
            else if (concept == CONCEPT_SCENE_DNA_SPIRAL || concept == CONCEPT_SCENE_DNA_SPIRAL_BRIGHTER) sprintf(speedBuf, "%.2fx", SPEED_SCENE_DNA_SPIRAL);
            else if (concept == CONCEPT_SCENE_DRIFT_ROSE || concept == CONCEPT_SCENE_DRIFT_ROSE_BRIGHTER) sprintf(speedBuf, "Spd: %u", SPEED_SCENE_DRIFT_ROSE);
            else if (concept == CONCEPT_SCENE_COLOR_TWINKLES) sprintf(speedBuf, "Spd: %u", SPEED_SCENE_COLOR_TWINKLES);
            else if (concept == CONCEPT_SCENE_VECTOR_ARMS) sprintf(speedBuf, "Spd: %u", SPEED_SCENE_VECTOR_ARMS);
            else if (concept == CONCEPT_SCENE_CHUNCHUN_SERP) sprintf(speedBuf, "Spd: %u", SPEED_SCENE_CHUNCHUN);
            else if (lissajousCard(concept)) sprintf(speedBuf, "Spd: %u", SPEED_SCENE_CHUNCHUN);
            else if (concept == CONCEPT_SCENE_BPM_CHECKERBOARD) sprintf(speedBuf, "Spd: %u", SPEED_SCENE_BPM_CHECKERBOARD);
            else if (concept == CONCEPT_SCENE_BOUNCING_BALLS) sprintf(speedBuf, "Self-Timed");
            else if (concept == CONCEPT_SCENE_PINWHEEL_ARMS) sprintf(speedBuf, "Spd: %u",SPEED_SCENE_PINWHEEL_ARMS);
            else if (concept == CONCEPT_SCENE_BLACKHOLE || concept == CONCEPT_SCENE_BLACKHOLE_SMOOTH) sprintf(speedBuf, "Self-Timed");
            else if (concept >= CONCEPT_SCENE_TEXT_FYB && concept <= CONCEPT_SCENE_TEXT_ISRAEL) sprintf(speedBuf, "%u ms", SPEED_TEXT_ICONS);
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
            else if (sineWaveCard(concept)) {
                WebRemote::publishVariant(0, "Version", "Radial wave 67%|Rocking wave 33%", rockingSineWave ? 1 : 0);
                if (rockingSineWave) WebRemote::publishVariant(1, "Rocks around", "X 50%|Y 50%", remoteEffectRoll(1, 2));
                else WebRemote::publishVariant(1, "Waves rise along", axes, remoteEffectRoll(1, 3));
            }
            else if (concept == CONCEPT_SCENE_FIREWORKS)
                WebRemote::publishVariant(0, "Mixed together", "Classic 33%|Loose 33%|Layered 33%", -1, false);
            else if (concept == CONCEPT_SCENE_KALEIDOSCOPE)
                WebRemote::publishVariant(0, "Version", "Hexagon and star 50%|Hexagon and diamond 50%", remoteEffectRoll(0, 2));
            else if (concept == CONCEPT_SCENE_HINGE_DANCE || concept == CONCEPT_SCENE_HINGE_DANCE_SMOOTH)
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
                case MOTION_STATIC:
                    if (shape == SHAPE_BOX && boxStepValleys(playingBoxStep)) {
                        Boxes::animateWavingCellValleys(durationMs, pal, SPEED_MOTION_STATIC);
                        break;
                    }
                    Shapes::animateStatic(shape, durationMs, rMode, pal, sModeTracker, SPEED_MOTION_STATIC, stretch); break;
                case MOTION_EXPAND_COLLAPSE: Shapes::animateExpandingCollapsing(shape, durationMs, rMode, pal, sModeTracker, SPEED_MOTION_EXPAND_COLLAPSE, stretch); break;
                case MOTION_SPRING:          Shapes::animateSpring(shape, durationMs, rMode, pal, sModeTracker, SPEED_MOTION_SPRING, stretch); break;
                case MOTION_TUMBLING:        Shapes::animateTumbling(shape, durationMs, rMode, pal, sModeTracker, SPEED_MOTION_TUMBLING, stretch); break;
                case MOTION_SPINNING:        Shapes::animateSpinning(shape, durationMs, spinSpeed, rMode, pal, sModeTracker, stretch); break;
            }
        } 
        else if (concept >= CONCEPT_SCENE_HINGE_DANCE && concept <= CONCEPT_SCENE_BOUNCE) { 
            if (concept == CONCEPT_SCENE_HINGE_DANCE) Planes::animateHingeDance(durationMs, SPEED_SCENE_HINGE_DANCE);
            else if (concept == CONCEPT_SCENE_SPLAT)  Planes::animateSplat(durationMs, SPEED_SCENE_SPLAT);
            else Planes::animateBounce(durationMs, SPEED_SCENE_BOUNCE);
        }
        else if (concept == CONCEPT_SCENE_SADDLE || sineWaveCard(concept)) { 
            const bool smoothWave = concept == CONCEPT_SCENE_SINE_WAVE_SMOOTH;
            if (concept == CONCEPT_SCENE_SADDLE) Surfaces::animateHyperbolicParaboloid(durationMs, SPEED_SCENE_SADDLE, (Orientation)random8(3), pal, sModeTracker, 15);
            else if (rockingSineWave) {
                // Around X or Y, a coin toss (owner, 2026-12-18; was always X).
                Surfaces::animateRockingSineWave(durationMs, SPEED_SCENE_SINE_WAVE, pal, sModeTracker, random8(2) == 1,
                                                 smoothWave ? Surfaces::WaveLook::Smooth : Surfaces::WaveLook::Crisp);
            } else if (smoothWave) {
                Surfaces::animateSmoothRadialWave(durationMs, (Orientation)random8(3), pal, sModeTracker, SPEED_SCENE_SINE_WAVE);
            } else {
                #ifndef TARGET_2026_CUBOID
                Surfaces::animateSineWave(durationMs, (Orientation)random8(3), WAVE_RADIAL, 360, pal, sModeTracker, SPEED_SCENE_SINE_WAVE);
                #else
                Surfaces::animateSineWaveSplit2026(durationMs, 360, (SplitWaveMode2026)random8(4), pal, sModeTracker, SPEED_SCENE_SINE_WAVE);
                #endif
            }
        }
        else { 
            switch(concept) {
                case CONCEPT_SCENE_TARTAN_OR_PASSING_PLANES:
                    if (useTartan) Patterns::animateTartan(durationMs);
                    else Planes::animatePassingPlanes(durationMs);
                    break;
                case CONCEPT_SCENE_SMASHING_PLANES:      Planes::animateSmashingPlanes(durationMs); break;
                case CONCEPT_SCENE_PLASMA_ARMS:     Streamers::animatePlasmaArms(durationMs); break;
                case CONCEPT_SCENE_AURORA:    Surfaces::animateAurora(durationMs); break;
                case CONCEPT_SCENE_BRUSH_XOR:
                    Shapes::animateBoxBrush(durationMs,TextureStudies::Brush(concept-CONCEPT_SCENE_BRUSH_XOR),pal);break;
                case CONCEPT_SCENE_KALEIDOSCOPE:
                    Kaleidoscope::animate(durationMs,random8(2)==0?Kaleidoscope::Look::HexagonStar:Kaleidoscope::Look::HexagonDiamond);break;
                case CONCEPT_SCENE_BRUSH_VORONOI:
                    Shapes::animateBoxBrush(durationMs,TextureStudies::Brush::Voronoi,pal,true);break;
                case CONCEPT_SCENE_FRACTAL_CAVERN: Surfaces::animateFractalCavern(durationMs); break;
                case CONCEPT_SCENE_FRACTAL_SCULPTURE: Surfaces::animateFractalSculpture(durationMs); break;
                case CONCEPT_SCENE_RECURSIVE_CUBE: Surfaces::animateRecursiveCube(durationMs); break;
                case CONCEPT_SCENE_FIBONACCI: Surfaces::animateFibonacci(durationMs); break;
                case CONCEPT_SCENE_COPRIME_WEAVE: Surfaces::animateCoprimeWeave(durationMs); break;
                case CONCEPT_SCENE_PRIME_SYMMETRY: Surfaces::animatePrimeSymmetry(durationMs); break;
                case CONCEPT_SCENE_PALETTE_REVIEW: PaletteReview::animate(); break;
#if INCLUDE_WLED_PALETTES
                case CONCEPT_SCENE_PALETTE_AUDITION:
                    Shapes::animateStatic(SHAPE_BOX, durationMs, RENDER_SOLID,
                                          WledPalettes::load(*paletteAudition), MODE_LINEAR_FLOW,
                                          SPEED_MOTION_STATIC);
                    break;
#endif
                case CONCEPT_SCENE_COMETS:        Streamers::animateComets(durationMs); break;
                case CONCEPT_SCENE_PLANE_TRAILS: Planes::animatePlaneTrails(durationMs); break;
                case CONCEPT_SCENE_THE_MATRIX:     Patterns::animateTheMatrix(durationMs); break;
                case CONCEPT_SCENE_NOISE_CLOUDS:    Streamers::animateNoiseClouds(durationMs); break;
                case CONCEPT_SCENE_METEOR:         Streamers::animateMeteor(durationMs); break;
                case CONCEPT_SCENE_PS_IMPACT:      Explosions::animatePSImpact(durationMs); break;
                case CONCEPT_SCENE_PS_FIRE:        Flows::animateFire(durationMs); break;
                case CONCEPT_SCENE_EYE_OF_SAURON:
                    EyeOfSauron::animateEyeOfSauron(durationMs);
                    break;
                case CONCEPT_SCENE_PS_VOLCANO: {
                    Flows::PSVolcanoSettings settings;
                    settings.plumeWidthScale = 1.5f;
                    Flows::animatePSVolcano(durationMs, settings);
                    break;
                }
                case CONCEPT_SCENE_PS_BOX:         Balls::animatePSBox(durationMs); break;
                case CONCEPT_SCENE_PS_WATERFALL: Flows::animatePSWaterfall(durationMs); break;
                case CONCEPT_SCENE_PS_GHOST_RIDER: Streamers::animateGhostRider(durationMs); break;
                case CONCEPT_SCENE_PS_GALAXY: {
                    Swirls::GalaxySettings settings;
                    settings.arms = random8(2, 4);
#if CUBINA_WEB_REMOTE
                    settings.arms = 2 + remoteRoll(0, 2, settings.arms - 2);
                    WebRemote::publishVariant(0, "Version", "Two arms 50%|Three arms 50%", settings.arms - 2);
#endif
                    Swirls::animatePSGalaxy(durationMs, settings);
                    break;
                }
                case CONCEPT_SCENE_PS_SPRAY: {
                    Streamers::SpraySettings settings;
                    // Leave room at the walls and floor for the spray to develop.
                    settings.leftRight = random8(38, 218);
                    settings.upDown = random8(38, 218);
                    settings.angle = random8(32);
                    Streamers::animateSpray(durationMs, settings);
                    break;
                }
                case CONCEPT_SCENE_PS_ATTRACTOR: {
                    Swirls::AttractorSettings settings;
                    settings.ageColor = true;
                    Swirls::animateAttractor(durationMs, settings, RainbowColors_p);
                    break;
                }
                case CONCEPT_SCENE_ATOMIC_ORBITS:    Swirls::animateAtomicOrbits(durationMs); break;
                case CONCEPT_SCENE_JULIA:          Surfaces::animateJulia(durationMs, 40 * SCALE_MS); break;
                case CONCEPT_SCENE_RAIN: {
                    uint8_t drops = random8(1, 4);
#if CUBINA_WEB_REMOTE
                    drops = 1 + remoteRoll(0, 3, drops - 1);
                    WebRemote::publishVariant(0, "Version", "Light rain 33%|Medium rain 33%|Heavy rain 33%", drops - 1);
#endif
                    Patterns::animateRain(durationMs, drops, SPEED_SCENE_RAIN, pal, sModeTracker); break;
                }
                // Julia Shell (trial): escape count 6+ only, shape changes at half speed.
                case CONCEPT_SCENE_JULIA_SHELL:
                    JuliaRenderer::animateJulia(durationMs, 40 * SCALE_MS, true, true, nullptr, nullptr, 0, 0, 6, 0.5f);
                    break;
                case CONCEPT_SCENE_TARTAN_FADE:    Patterns::animateTartan(durationMs, 24, Patterns::TARTAN_FADE); break;
                case CONCEPT_SCENE_PASSING_PLANES_FADE: Planes::animatePassingPlanes(durationMs, 24, true); break;
                case CONCEPT_SCENE_TARTAN:         Patterns::animateTartan(durationMs); break;
                case CONCEPT_SCENE_TARTAN_HOLLOW:  Patterns::animateTartan(durationMs, 24, Patterns::TARTAN_HOLLOW); break;
                case CONCEPT_SCENE_CYCLONE:        Swirls::animateCyclone(durationMs, random8(2, 3), 0.04f, pal, sModeTracker, SPEED_SCENE_CYCLONE); break;
                case CONCEPT_SCENE_VERT_STREAMER:  Streamers::animateVerticalStreamer(durationMs, SPEED_SCENE_VERT_STREAMER, 0.1875f, pal, sModeTracker); break;
                case CONCEPT_SCENE_TORNADO:        Swirls::animateTornado(durationMs, 25, pal, SPEED_SCENE_TORNADO); break;
                case CONCEPT_SCENE_SPRING_SCULPTURE: SpringSculpture::animate(durationMs);break;
                case CONCEPT_SCENE_VAPOR_BURST: SculptureBurst::animate(durationMs);break;
                case CONCEPT_SCENE_SHAPE_MORPH: ShapeMorph::animate(durationMs);break;
                case CONCEPT_SCENE_FLOATING_RINGS: Streamers::animateFloatingRings(durationMs);break;
                case CONCEPT_SCENE_FLOATING_RINGS_08: Streamers::animateFloatingRings(durationMs,0.8f);break;
                case CONCEPT_SCENE_HINGE_DANCE_SMOOTH: Planes::animateHingeDance(durationMs, SPEED_SCENE_HINGE_DANCE, HingeLook::Smooth); break;
                case CONCEPT_SCENE_SPLAT_QUICK: Planes::animateSplat(durationMs, SPEED_SCENE_SPLAT, 8); break;
                case CONCEPT_SCENE_HULA:           Streamers::animateHula(durationMs, 20, pal, SPEED_SCENE_HULA); break;
                case CONCEPT_SCENE_RANDOM_FALL:    Patterns::animateRandomFall(durationMs, SPEED_SCENE_RANDOM_FALL, SPEED_SCENE_RANDOM_FALL * 2.0f); break;
                case CONCEPT_SCENE_FIREWORKS:      Explosions::animateFireworks(durationMs); break;
                case CONCEPT_SCENE_PIPES:          Streamers::animateVerticalPipes(durationMs, SPEED_SCENE_PIPES); break;
                case CONCEPT_SCENE_WILD_MOUSE:
                    Streamers::animateWildMouse(durationMs, SPEED_SCENE_WILD_MOUSE);
                    break;
                case CONCEPT_SCENE_ATOM_SMASHER:   Explosions::animateAtomSmasher(durationMs); break;
                case CONCEPT_SCENE_WOBBLING_DISH:  Surfaces::animateWobblingDish(durationMs, false, SPEED_SCENE_WOBBLING_DISH); break;
                case CONCEPT_SCENE_WOBBLING_DISH_SMOOTH: Surfaces::animateWobblingDish(durationMs, false, SPEED_SCENE_WOBBLING_DISH, true); break;
                case CONCEPT_SCENE_HELIX:          Streamers::animateWhatTheHelix(durationMs, SPEED_SCENE_HELIX); break;
                case CONCEPT_SCENE_HELIX_SMOOTH:   Streamers::animateWhatTheHelix(durationMs, SPEED_SCENE_HELIX, true); break;
                case CONCEPT_SCENE_FLYING_BOX:     Boxes::animateFlyingBox(durationMs, SPEED_SCENE_FLYING_BOX); break;
                case CONCEPT_SCENE_MOVING_BOXES:   Boxes::animateMovingBoxes(durationMs, SPEED_SCENE_MOVING_BOXES); break;
                case CONCEPT_SCENE_ROLLING_BALL: {
                    RenderMode ballMode = random8(100) < 30 ? RENDER_SHELL : RENDER_SOLID;
#if CUBINA_WEB_REMOTE
                    ballMode = remoteRoll(0, 2, ballMode == RENDER_SHELL) ? RENDER_SHELL : RENDER_SOLID;
                    WebRemote::publishVariant(0, "Version", "Solid ball 70%|Hollow ball 30%", ballMode == RENDER_SHELL ? 1 : 0);
#endif
                    Balls::animateRollingBall(durationMs, ballMode, pal, sModeTracker, SPEED_SCENE_ROLLING_BALL); break;
                }
                case CONCEPT_SCENE_BOUNCING_BALL:  Balls::animateBouncingBall(durationMs, SPEED_SCENE_BOUNCING_BALL); break;
                
                case CONCEPT_SCENE_DNA_SPIRAL:     Streamers::animateDNASpiral(durationMs, RainbowColors_p, SPEED_SCENE_DNA_SPIRAL); break;
                case CONCEPT_SCENE_DNA_SPIRAL_BRIGHTER: Streamers::animateDNASpiral(durationMs, RainbowColors_p, SPEED_SCENE_DNA_SPIRAL, true); break;
                case CONCEPT_SCENE_DRIFT_ROSE:     Streamers::animateDriftRose3D(durationMs, RainbowColors_p, SPEED_SCENE_DRIFT_ROSE); break;
                case CONCEPT_SCENE_DRIFT_ROSE_BRIGHTER:
                    Streamers::animateDriftRose3D(durationMs, RainbowColors_p, SPEED_SCENE_DRIFT_ROSE, nullptr, nullptr, 0, true); break;
                case CONCEPT_SCENE_COLOR_TWINKLES: Patterns::animateColorTwinkles(durationMs, SPEED_SCENE_COLOR_TWINKLES, 128); break;
                case CONCEPT_SCENE_VECTOR_ARMS: Streamers::animateVectorArms(durationMs, SPEED_SCENE_VECTOR_ARMS); break;
                case CONCEPT_SCENE_CHUNCHUN_SERP:  Streamers::animateChunchunVolumetric(durationMs, pal, SPEED_SCENE_CHUNCHUN, 32, CHUNCHUN_SERPENTINE); break;
                case CONCEPT_SCENE_CHUNCHUN_LISSAJOUS: Streamers::animateChunchunVolumetric(durationMs, pal, SPEED_SCENE_CHUNCHUN, 128, CHUNCHUN_LISSAJOUS); break;
                case CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH: Streamers::animateChunchunLissajousSmooth(durationMs, pal, SPEED_SCENE_CHUNCHUN); break;
                case CONCEPT_SCENE_CHUNCHUN_LISS_THICK:  Streamers::animateChunchunLissajousSmooth(durationMs, pal, SPEED_SCENE_CHUNCHUN, 1.2f); break;
                case CONCEPT_SCENE_BPM_CHECKERBOARD:   Patterns::animateBpmVolumetric(durationMs, pal, SPEED_SCENE_BPM_CHECKERBOARD, BPM_CHECKERBOARD); break;
                case CONCEPT_SCENE_BOUNCING_BALLS:    Balls::animateBouncingBalls(durationMs, pal); break;
                case CONCEPT_SCENE_PINWHEEL_ARMS:
                    Swirls::animatePinwheelArms(max(durationMs, Swirls::pinwheelArmsCycleMs), SPEED_SCENE_PINWHEEL_ARMS, true);
                    break;
                case CONCEPT_SCENE_BLACKHOLE:      Swirls::animateBlackHole(durationMs); break;
                case CONCEPT_SCENE_BLACKHOLE_SMOOTH:
                    Swirls::animateBlackHole(durationMs, 15, RainbowColors_p, MODE_LINEAR_FLOW, ORBIT_SYNC, true); break;

                case CONCEPT_SCENE_LAVA_LAMP: {
                    // Owner, 2026-12-17: the 2.5x speed was too fast for a lava lamp; removed.
                    if (random8(2) == 0) Balls::animateLavaLamp(durationMs, 1.0f * SCALE_RATE, 0.20f, pal);
                    else Balls::animateLavaLamp(durationMs, 0.3f * SCALE_RATE, 0.20f, pal);
                    break;
                }

                // --- BILLBOARD DECK ---
                case CONCEPT_SCENE_TEXT_FYB: 
                    Letters::scrollTextCycles("Fuck Yer `C27` Burn", TEXT_CYCLES, 1.0f, 1.0f, SPEED_TEXT_ICONS, CRGB::Yellow, LavaColors_p, MODE_NOISE_FIELD, true, 75); break;
                case CONCEPT_SCENE_ICONS_CCW: 
                    Icons::scrollIcons("{(1.2.3),(4.5.6),(7.8.9.10),(11.12.13.14),(15.16.17.18),(19.20),21,22,23,24,25,26,27,28,30,31,32}", durationMs, SPEED_TEXT_ICONS, 120, false); break;
                case CONCEPT_SCENE_ICONS_CW: 
                    Icons::scrollIcons("{(1.2.3),(4.5.6),(7.8.9.10),(11.12.13.14),(15.16.17.18),(19.20),21,22,23,24,25,26,27,28,30,31,32}", durationMs, SPEED_TEXT_ICONS, 120, true); break;
                case CONCEPT_SCENE_TEXT_PIZZA: 
                    Letters::scrollTextCycles("`R30` KINKY PIZZA `R30`", TEXT_CYCLES, 1.0f, 1.0f, SPEED_TEXT_ICONS, CRGB::Gold, OceanColors_p, MODE_NOISE_FIELD, false, 75); break;
                case CONCEPT_SCENE_TEXT_CUBINA: 
                    Letters::scrollTextCycles("`(4.5.6)` CUBINA `C27`", TEXT_CYCLES, 1.0f, 1.0f, SPEED_TEXT_ICONS, CRGB::Gold, OceanColors_p, MODE_NOISE_FIELD, false, 75); break;
                case CONCEPT_SCENE_TEXT_YES: 
                    Letters::scrollTextCycles("`25` Just Say Yes `24`", TEXT_CYCLES, 1.0f, 1.0f, SPEED_TEXT_ICONS, CRGB::White, ForestColors_p, MODE_NOISE_FIELD, false, 85); break;
                case CONCEPT_SCENE_TEXT_YEAH: 
                    Letters::scrollTextCycles("`C27` FUCK `23` YEAH! `28`", TEXT_CYCLES, 1.0f, 1.0f, SPEED_TEXT_ICONS, CRGB::Yellow, LavaColors_p, MODE_NOISE_FIELD, false, 75); break;
                case CONCEPT_SCENE_TEXT_ISRAEL: 
                    Letters::scrollTextCycles("`HeM` `HySral` `HHy` `29`", TEXT_CYCLES, 1.0f, 1.0f, SPEED_TEXT_ICONS, CRGB::White, OceanColors_p, MODE_LINEAR_FLOW, false, 75, true); 
                    break;
                            
                // --- GAMES ---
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
// PUBLIC NAMESPACE IMPLEMENTATION
// =========================================================================================

namespace TestDemo {

    PlaybackOrder &animationOrder() {
        // Descending = the viewing order: orderedConcepts is listed in
        // reverse, so this starts with the Box textures, then the other
        // shapes, then the scenes, text last (BurnCube too, owner 2026-12-14).
        static PlaybackOrder order = PlaybackOrder::Descending;
#if CUBINA_CHECK_SPACERS
        // The requested baseline is the complete RANDOMIZED playlist.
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
            // Shuffled decks already moved their cursor BEFORE drawing.
            // Ordered playback also accepts Next between app calls, when
            // stopPlayback has cleared animationSceneActive. CubeSystem
            // consumes the revision at that checkpoint before relaunching.
            if (orderedConcepts[seqIndex] == CONCEPT_SHAPE_BOX && orderedBoxStep != 0) return;
#if INCLUDE_WLED_PALETTES
            if (orderedConcepts[seqIndex] == CONCEPT_SCENE_PALETTE_AUDITION) {
                if (++paletteAuditionIndex < WledPalettes::count) return;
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
        const int at = next(remoteShaderIndex(shaders, count), count);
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
                if (index < boxStepCount) orderedBoxStep = index;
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

  void runHardwareWiringTest() {
        Serial.println("\n--- STARTING FAST BOOT DIAGNOSTIC ---");
        
        // 16 distinct colors wrapping the hue wheel
        CRGB testColors[16] = { 
            CRGB::Red, CRGB::OrangeRed, CRGB::Orange, CRGB::Gold, 
            CRGB::Yellow, CRGB::Chartreuse, CRGB::Green, CRGB::MediumSpringGreen, 
            CRGB::Cyan, CRGB::DeepSkyBlue, CRGB::Blue, CRGB::Indigo, 
            CRGB::DarkViolet, CRGB::Magenta, CRGB::DeepPink, CRGB::White
        };

        Serial.println("Test 1: Rainbow hold (5 s)...");
        clearAll(); 
        for (uint8_t x = 0; x < RNDR_X; x++) {
            CRGB planeColor = testColors[x % 16]; 
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                for (uint8_t z = 0; z < RNDR_Z; z++) setVoxel(x, y, z, planeColor); 
            }
        }
        showCube(); 
        Serial.println("Test 1: Showcube rainbow hold start");
        
        delay(5000);
        Serial.println("Test 1: End Rainbow hold...");

        Serial.println("Test 2: Sweeping X-Planes (Left to Right)...");
        for (uint8_t x = 0; x < RNDR_X; x++) {
            clearAll(); CRGB planeColor = testColors[x % 16];
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                for (uint8_t z = 0; z < RNDR_Z; z++) setVoxel(x, y, z, planeColor); 
            }
            showCube(); delay(600); 
        }
        clearAll(); showCube();
        Serial.println("--- BOOT DIAGNOSTIC COMPLETE ---\n");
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
#ifdef HARDWARE_BURNCUBE
            // BurnCube (owner, 2026-12-16): 35 s per card for note-taking, was
            // 15 (each Box texture and each shape motion is its own step).
            durationMs = 35000;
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
                        bool isBillboard = (i >= CONCEPT_SCENE_TEXT_FYB && i <= CONCEPT_SCENE_TEXT_ISRAEL);
                        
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
                        Serial.printf("\n=======================================\n   SHUFFLING THE BILLBOARD DECK (Play %d of %d)! \n=======================================\n", currentBillboardRep, BILLBOARD_DECK_REPETITIONS);
                    } else {
                        // Loop Art
                        artIndex = 0;
                        shuffledBoxStep = 0;
                        Detail::shuffleDeck(artDeck, artDeckSize, pickNormalDeckIndex);
                        Serial.printf("\n=======================================\n   SHUFFLING THE ART DECK (Play %d of %d)! \n=======================================\n", currentArtRep, ART_DECK_REPETITIONS);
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
                        Serial.printf("\n=======================================\n   SHUFFLING THE ART DECK (Play %d of %d)! \n=======================================\n", currentArtRep, ART_DECK_REPETITIONS);
                    } else {
                        // Loop Billboard
                        billboardIndex = 0;
                        Detail::shuffleDeck(billboardDeck, billboardDeckSize, pickNormalDeckIndex);
                        Serial.printf("\n=======================================\n   SHUFFLING THE BILLBOARD DECK (Play %d of %d)! \n=======================================\n", currentBillboardRep, BILLBOARD_DECK_REPETITIONS);
                    }
                }
            }

            // --- FETCHING THE CONCEPT ---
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
            
#if !INCLUDE_WLED_PALETTES
            // Preserve the original Box shuffle when the expanded pool is disabled.
            static CRGBPalette16 boxPalettes[5] = {RainbowColors_p, LavaColors_p, ForestColors_p, OceanColors_p, PartyColors_p};
            static const char* boxPaletteNames[5] = {"Rainbow", "Lava", "Forest", "Ocean", "Party"};
#endif
            
            uint8_t &boxStep = isTestMode ? orderedBoxStep : shuffledBoxStep;
            if (motion == MOTION_STATIC) {
                if (shape == SHAPE_BOX) { 
                    playingBoxStep = boxStep;
                    sModeTracker = boxStepShader(boxStep);
                    if (boxStepHollow(boxStep)) rMode = RENDER_SHELL;
#if !INCLUDE_WLED_PALETTES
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
            // THE BOX PALETTE ENFORCER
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
#if INCLUDE_WLED_PALETTES
                    pal = PaletteUtils::getRandomPalette(rMode != RENDER_WIREFRAME, sModeTracker);
#else
                    // The four original box brushes use the shuffled palettes.
                    const int palIndex = boxStep >= 1 && boxStep <= 4 ? boxStep - 1 : random8(5);
                    pal = boxPalettes[palIndex];
                    strcpy(PaletteUtils::getPaletteNameBuffer(), boxPaletteNames[palIndex]);
#endif
                }
                
                // Hollow and Dark Valleys keep the full card's colors, to compare them.
                if (playingBoxStep >= boxShaderCount && wavingCellPalette >= 0) {
                    const bool party = wavingCellPalette == 6;
                    pal = party ? CRGBPalette16(PartyColors_p) : CRGBPalette16(RainbowColors_p);
                    PaletteUtils::describePalette(party ? "Party (Neon Mix)" : "Rainbow", party ? 6 : 11);
                }

                // Increment tracker AFTER assignment is complete
                boxStep = (boxStep + 1) % boxStepCount;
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
            if (isSelfManagedScene(concept)) { sModeTracker = MODE_SOLID; pal = PartyColors_p; }
            else if (concept == CONCEPT_SCENE_BRUSH_XOR) {
                if(random8(2)==0){pal=RainbowColors_p;PaletteUtils::describePalette("Rainbow",11);}
                else {pal=PartyColors_p;PaletteUtils::describePalette("Party",6);}
                sModeTracker=MODE_LINEAR_FLOW;
            } else if (concept == CONCEPT_SCENE_BRUSH_VORONOI) {
                // Stable, fully bright rainbow seed colors; only cells move.
                pal=RainbowColors_p;PaletteUtils::describePalette("Rainbow / fixed seed colors",11);
                sModeTracker=MODE_SPATIAL_GRADIENT;
            } else if (concept == CONCEPT_SCENE_BOUNCING_BALLS) {
                sModeTracker = MODE_SPATIAL_GRADIENT;
                pal = PaletteUtils::getRandomPalette(false, sModeTracker);
            }
            else {
                // Ensure the required "No Solids" scenes are fully protected from random solid rolls
                bool allowSolid = (concept != CONCEPT_SCENE_HULA && concept != CONCEPT_SCENE_VERT_STREAMER && concept != CONCEPT_SCENE_TORNADO && concept != CONCEPT_SCENE_CHUNCHUN_SERP && !lissajousCard(concept) && concept != CONCEPT_SCENE_BPM_CHECKERBOARD) && (random8(100) < 25);
                
                if (concept == CONCEPT_SCENE_SADDLE || sineWaveCard(concept) || concept == CONCEPT_SCENE_ROLLING_BALL) {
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
                else if (sineWaveCard(concept) && sModeTracker == MODE_UNIFORM_CYCLE) {
                    // Owner, 2026-12-17: Uniform Cycle is a Rainbow cycle. Other palettes'
                    // dark stretches dimmed the whole sheet at once.
                    pal = RainbowColors_p;
                    PaletteUtils::describePalette("Rainbow", 11);
                }
                else if (concept == CONCEPT_SCENE_VERT_STREAMER || concept == CONCEPT_SCENE_SADDLE ||
                         sineWaveCard(concept)) {
                    pal = PaletteUtils::getSmartPalette(sModeTracker, true);
                }
                else if (sModeTracker == MODE_SOAP || sModeTracker == MODE_WAVING_CELL) {
                    pal = PaletteUtils::getSmartPalette(sModeTracker);
                }
                else if (concept == CONCEPT_SCENE_TORNADO || concept == CONCEPT_SCENE_LAVA_LAMP ||
                         concept == CONCEPT_SCENE_BPM_CHECKERBOARD) {
                    pal = PaletteUtils::getRandomOrganicPalette(false, sModeTracker); // Satisfies "random palette no solids" requirement
                }
                else {
                    pal = PaletteUtils::getSmartPalette(sModeTracker);
                }
            }        
        }

#if CUBINA_WEB_REMOTE
        if (!isTestMode) remoteLook = kRemoteNoLook;
        if (remoteOwnPlanCard(concept)) remoteShown = {concept, motion, rMode, sModeTracker, -1}; // remotePlan applies it.
        else remoteApplyLook(concept, motion, rMode, sModeTracker, pal);
        // Previous must bring these two back in the colors they had.
        if (isTestMode && shape == SHAPE_BOX && playingBoxStep >= boxShaderCount && remoteCount)
            remoteHistory[remoteCursor].look.color = remoteShown.color;
#endif
        if (concept == CONCEPT_SHAPE_BOX && playingBoxStep == boxShaderCount - 1)
            wavingCellPalette = PaletteUtils::lastPaletteDescription().id;
        Detail::animationDurationHeld() = animationHoldUntilNext() || cardWaitsForNext(concept);
        animationSceneActive = true;
        animationSceneOrdered = isTestMode;
#if CUBINA_WEB_REMOTE
        {
            Detail::RemoteCard &card = Detail::remoteCard();
            card.active = true;
            card.startMs = SceneClock::wallMillis();
            card.durationMs = durationMs;
            WebRemote::cardStarted(card.startMs, durationMs);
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
            remoteNextCard(animationOrder() == PlaybackOrder::Descending ? -1 : 1);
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
