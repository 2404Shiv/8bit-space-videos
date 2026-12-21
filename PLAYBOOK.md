# 8bit.architecture: how to make an episode
Format the owner approved (model: episodes/001_shot_by_a_dead_star):
- Something in space happens to a human body, then the body repairs itself, zooming from astronaut to tissue to cell to molecule.
- 30 seconds MAX. 1080x1920, 270x480 native pixels, 30 fps.
- First line is a shock hook ("YOU JUST GOT SHOT BY A DEAD STAR"). New surprising fact every 1.5 to 2 seconds. End on a line that makes it about the viewer.
- Tone: funny, blunt, like telling a mate. NOT educational or formal. No textbook labels; give molecules nicknames (THE CLAMPS, THE WELDER).
- Light game feel: HP bars, counters, time-skip stamps. NO game over screens, NO countdowns.
- Music: NO chiptune or bleeps. Dark tense intro, then a sneaky plucked-bass groove, soft foley effects (see music.py).
- Original art only; never copy another account's drawings.
- Every fact checked against a reliable source before rendering.
- No strobing: at most 3 bright full-screen flashes in any second.
- Captions: two lines, max 22 characters each at size 2, y 374 and 395. Keep key art between y 100 and 360.
- Draw a contact sheet and LOOK at it before the full render. Audio must stay under 128 kbps for Buffer.
Do not repeat a topic in episodes/. 
Topic ideas: bones in space; no spacesuit; the bends on a spacewalk; moon dust in lungs; space blindness; frostbite in space; radiation and hair; muscles in zero g; blood in zero g; re-entry g-force.

## Steps for one run (one run = one new episode)
1. Read this file, then study episodes/001_*/video.c and music.py closely: they set the quality bar. List episodes/ so no topic, hook or visual idea repeats.
2. Pick a topic. Research it and check every fact against at least one reliable source. Save the claims and links in episodes/NNN_name/facts.md.
3. Write a beat list: hook at 0 s, impact inside the first second, zoom in, damage, repair step by step, closing line about the viewer.
4. Write video.c with NEW scenes drawn for this topic. Reuse the engine (eng.h, astro.h) and helpers such as the z-buffered balls, voronoi tissue and HUD, but do not re-skin episode 001: at least two thirds of the screen time must be new art.
5. Write music.py: same mood, but a different key, tempo and bass line each time, with foley timed to the picture.
6. Render frames as contact sheets and look at them at full size. Fix cut-off text, overlapping labels, empty frames, popping objects and strobing. Render contact sheets again until clean.
7. ./build.sh episodes/NNN_name, then check out.mp4: 1080x1920, 30 s or less, audio present and under 128 kbps, under 100 MB.
8. Upload to Buffer and schedule it as the scheduled task says. Nobody reviews it first, so only schedule it if every check above passed; otherwise save it as a draft and say why. Commit source files, never the mp4.
If an episode is not as good as 001, save it as a draft, do not schedule it, and say so.

## Caption style
One or two short funny lines plus 4 to 5 hashtags, always including #space #8bit #pixelart.

## More topics
solar flare hits an astronaut; micrometeorite through the hand; heart shrinking in zero g; taste and smell in space; kidney stones in space; spine stretching; immune system in space; losing your suit's oxygen; burns from the Sun side; Mars dust in lungs; Venus air on skin; Titan cold; g-force blackout; decompression ears; space sickness and the inner ear; sleep and 16 sunrises a day; wound healing in zero g; eye flashes from cosmic rays; stomach acid in zero g; fingernails falling off in gloves; dehydration in space; carbon dioxide headache in a cabin; walking again after 6 months in orbit.
