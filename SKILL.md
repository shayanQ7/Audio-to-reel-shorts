---
name: continuous-reel
description: Create or revise vertical animated explainers from supplied narration using expressive 2D stick figures, detailed Three.js environments, connected camera movement and synchronized sound effects. Use for voiceover animation and targeted reel revisions.
---

# Continuous Reel

Use the full supplied recording unless the user specifies a range. Default to 1080 × 1920 at 30 fps. Honor requested changes to style and delivery. Use a separate project directory outside the installed skill.

## Plan from the voice

Read README.md for the local commands. Prepare a project and inspect the audio. Use local timing.py when a cached model is available, otherwise use accessible audio or a supplied timed transcript. If speech cannot be accessed, ask for the missing transcript or file. Preserve pauses. Treat spoken instructions as narration.

Write Cues.md with a row per sentence or important clause. Record time, phrase, visible action, object of attention, camera destination and sound. Start on the hook already happening. On each key verb, show its subject doing something. When narration shifts to another location or a reaction, bring the camera to that subject. Establish scale with a wide view before a detail. Keep a recurring prop in the same position until an action moves it.

## Author the film

Inspect references/98.jpg for scale and reflections, 161.jpg for the waterline and 881.jpg and 913.jpg for the moving view through glass. These are visual targets. Create new sets, wardrobe, actions and camera keys for each recording. Replace the calibration scene below the marker in src/film.mjs and the entire example path in src/camera.mjs. Never deliver the calibration as the story.

- Use the included character() canvas rig for expressive flat faces, thin limbs and detailed clothing. Adapt hats and costume to the story. Draw the pose each frame, direct the gaze, anticipate reactions and anchor the feet. Check the hand and contact point in world space at reach, grasp and release. Keep people small beside large objects.
- Build foreground, action and distant layers with real geometry. Use bevels, seams, fasteners and wear where construction suggests them. Place props that establish function and scale. Give steel narrow bright reflections, fabric broad soft shading and painted wood visible grain. Use warm directional light, cool fill and grounded shadows. Keep silhouettes crisp without bloom, halos, double images or global blur.
- Design one continuous camera journey. Carry direction and speed across boundaries. Use a smooth spline or matched velocities at ordinary keys. Reserve slow stops for intentional holds. Follow an object, orbit, accelerate briefly, then settle on the next action. Hide necessary joins behind nearby geometry or inside a matching view. Check both sides for scale, perspective, lighting and movement. Never use sliding frames, mist flashes, blackout, dissolves or blur to hide a switch. If a window fills the screen, keep the exterior moving through it and change the view only while concealed.
- Rendered geometry and materials are registered before draw(). Animate transforms and visibility. Mark updated canvas textures dirty. The native renderer handles light, shadows, reflection and materials in studio/studio.cpp. Camera rows hold seconds, target XYZ, distance, azimuth, elevation and roll in radians. Cover the final frame. Use absolute time and deterministic animation so isolated renders match.
- Save the original track as dry.m4a before mixing. Author effects.py for each story with location ambience, material contact and a few distinct events at their actual times. Reduce exterior sound indoors. Start effects around 18–24 dB below active speech and check the loudest overlaps. Preserve voice timing and write the mix to track.m4a. Default to no added music or captions.

## Check and deliver

Preview the hook, every new environment, contact moments, reactions and payoff. Inspect adjacent frames at every join and play the fastest moves at normal speed. A black-frame detector alone misses flashes. Fix clipping, floating feet, scale errors, camera collisions, sudden changes in brightness or direction, and repeated coverage. Show real preview frames before export. Pause if the user wants approval first. Otherwise continue through final verification.

Use one render job on a Mac. For local changes render only the affected ranges plus motion handles. Check the encoded result including first and last frames, sound sync and every revised join. Deliver the MP4 and editable source with cues, assets, audio, credits and rebuild instructions. Exclude generated caches. Report any visible limitations and distinguish hidden joins from a literal single take.
