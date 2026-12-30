#pragma once
// The Music app's list on the guest page: every enabled routine of the audio
// deck once, in the page's order, by group. The first column is the routine's
// name in TestDemoAudio.cpp, whose own order (Next on the command board) stays
// as it is. tests/card_index_test.py checks this and MusicArt.h. Plain text:
// no quotes or backslashes.
struct AudioCardText { const char *routine, *group, *name, *text; };
constexpr AudioCardText kAudioCards[] = {
    {"Cube Division Beat", "On the Beat", "Cube Division", "Boxes burst open on every beat, then split into more"},
    {"Tetra Division Beat", "On the Beat", "Tetra Division", "Pyramids pulse on every beat and split into more"},
    {"Crystal", "On the Beat", "Crystal", "A crystal builds itself a layer a beat, with a white heartbeat"},
    {"Lattice", "On the Beat", "Lattice", "Crossing rods that drift in slow songs and jump in fast ones"},
    {"Cymatics", "On the Beat", "Cymatics", "Pools of light that swap colors on every beat"},
    {"Breathe", "On the Beat", "Breathe", "One big shape breathes in time with the song"},

    {"Puddle Beat", "Bursts", "Puddle Beat", "Splashes of color on every beat, bigger when it is louder"},
    {"Corner Burst", "Bursts", "Corner Burst", "A wave swells from one corner, then breaks loose"},
    {"Freqwave", "Bursts", "Freqwave", "Every beat sends out a box or a ball, in the color of the strongest note"},
    {"Static Cartoons", "Bursts", "Static Cartoons", "Sparks with long arms crackle in the dark"},
    {"Audio Rain", "Bursts", "Rain", "A shower of drops falls on every beat"},

    {"GEQ", "High and Low Notes", "Equalizer", "Bars for low to high notes, with the bass in the middle"},
    {"PS GEQ", "High and Low Notes", "Particle Equalizer", "The notes shoot up like colored fountains"},
    {"Frequency Planes / Discs", "High and Low Notes", "Frequency Planes", "Stacked sheets, low notes in the middle, high at the ends: strong notes grow wide"},
    {"Frequency Cubes 8 Bands Corner", "High and Low Notes", "Frequency Cubes", "Eight cubes, each growing with its own notes"},
    {"Funky Plank", "High and Low Notes", "Funky Plank", "Low to high notes across each side: strong ones burn brighter, then scroll down"},

    {"Air Dancer", "Dancers", "Air Dancer", "Six floppy tube dancers, blown up by the beat"},
    {"Bouncing Balls Audio", "Dancers", "Bouncing Balls", "Square sets of balls, two sets kicked into the air on each beat"},
    {"Bouncing Balls Wave", "Dancers", "Bouncing Balls Wave", "A floor full of balls, thrown up in waves on the beat"},
    {"Audio Shapes", "Dancers", "Audio Shapes", "A tumbling drum or diamond, with corners that swell"},
    {"Tile Planet", "Dancers", "Tile Planet", "A tumbling planet whose tiles jump up on the beat"},
    {"Fire Audio", "Dancers", "Fire", "A fire fed by the music: loud songs burn high"},

    {"Waverly", "Flowing", "Waverly", "Rolling hills of color that rise with the volume"},
    {"Drift Rose Volume", "Flowing", "Drift Rose", "A spinning flower that opens as it gets louder"},
    {"Plasmoid Depth Mirror", "Flowing", "Plasmoid", "Drifting stripes that thicken with the volume"},
    {"Music Sheet Lurch Smooth Calm", "Flowing", "Music Sheet", "A silky sheet of waves, pushed along by the beat"},
    {"Rotating Planes", "Flowing", "Rotating Planes", "Turning planes that surge ahead on the beat"},
    {"Vector Arms Audio", "Flowing", "Vector Arms", "Long rays wander and leap with the beat"},

    {"Music Box: Soap", "Music Box", "Soap", "Swirling soap colors that keep time"},
    {"Music Box: Linear Flow", "Music Box", "Linear Flow", "Stripes rock, march and flip their colors, all on the beat"},
    {"Music Box: Distance Field", "Music Box", "Distance Field", "Glowing blobs sway, circle and change color, all on the beat"},
};
constexpr int kAudioCardCount = sizeof(kAudioCards) / sizeof(kAudioCards[0]);
