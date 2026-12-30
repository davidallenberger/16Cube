"""The phone pages' list of animations (render-board/src/CardText.h).

Every enabled card has exactly one name and sentence, in the deck's own order,
so the page's groups are unbroken; texts are safe inside the page's JSON and
fit sendCards' line; every card has its own drawing (AnimationArt.h).
"""
from pathlib import Path
import re

SRC = Path(__file__).resolve().parents[1] / 'render-board/src'
deck = (SRC / 'TestDemo.cpp').read_text()


def strip(text):
    return re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)


def block(start, end='};'):
    at = deck.index(start) + len(start)
    return strip(deck[at:deck.index(end, at)])


enum = [n for n in re.findall(r'CONCEPT_\w+', strip(deck[deck.index('CONCEPT_SHAPE_BOX'):deck.index('CONCEPT_COUNT')]))]
enabled = [v == 'true' for name in ('const ShapeRule SHAPE_RULES[] = {', 'const SceneRule SCENE_RULES[] = {')
           for v in re.findall(r'\{\s*(true|false)', block(name))]
assert len(enum) == len(enabled), (len(enum), len(enabled))
on = dict(zip(enum, enabled))
order = [c for c in reversed(re.findall(r'CONCEPT_\w+', block('constexpr ConceptType orderedConcepts[] = {'))) if on[c]]

rows = re.findall(r'\{(CONCEPT_\w+), "([^"]*)", "([^"]*)", "([^"]*)"\}', (SRC / 'CardText.h').read_text())
assert [r[0] for r in rows] == order, set(order) ^ {r[0] for r in rows} or 'order differs from the deck'
assert len({r[2] for r in rows}) == len(rows), 'two animations share a name'
groups = []
for _, group, name, text in rows:
    assert name and text and '\\' not in name + text
    assert len(f',["{group}","{name}","{text}"]') < 200
    if not groups or groups[-1] != group:
        groups.append(group)
assert len(set(groups)) == len(groups), 'a group is split'
art = (SRC / 'AnimationArt.h').read_text()
drawn = re.findall(r"^'([^']+)':\(\)=>", art, flags=re.M)
assert sorted(drawn) == sorted(r[2] for r in rows), set(drawn) ^ {r[2] for r in rows}
# Off on the BurnCube only (owner, 2026-12-21): Julia 3D.
assert re.findall(r'true && !onBurnCube', block('const SceneRule SCENE_RULES[] = {')) == ['true && !onBurnCube']
assert '/* Julia */ { true && !onBurnCube, 1 }' in deck

# The Music app: every enabled audio routine once, by group, each drawn once.
audio = (SRC / 'TestDemoAudio.cpp').read_text()
at = audio.index('const AudioRoutine audioRoutines[] = {')
routines = re.findall(r'\{\s*(true|false), "([^"]*)"', strip(audio[at:audio.index('};', at)]))
songs = re.findall(r'\{"([^"]*)", "([^"]*)", "([^"]*)", "([^"]*)"\}', (SRC / 'AudioCardText.h').read_text())
live = [name for enabled, name in routines if enabled == 'true']
assert sorted(r[0] for r in songs) == sorted(live), set(live) ^ {r[0] for r in songs}
assert len({r[2] for r in songs}) == len(songs), 'two audio animations share a name'
kinds = []
for _, group, name, text in songs:
    assert group and name and text and '\\' not in group + name + text
    assert len(f',["{group}","{name}","{text}"]') < 200
    if not kinds or kinds[-1] != group:
        kinds.append(group)
assert len(set(kinds)) == len(kinds), 'an audio group is split'
drawn = re.findall(r"^'([^']+)':\(\)=>", (SRC / 'MusicArt.h').read_text(), flags=re.M)
assert sorted(drawn) == sorted(r[2] for r in songs), set(drawn) ^ {r[2] for r in songs}
print(f'Music list: {len(songs)} enabled audio cards in {len(kinds)} groups, each named, described and drawn once')
print(f'Animation list: {len(rows)} enabled cards in {len(groups)} groups, each named, described and drawn once')
