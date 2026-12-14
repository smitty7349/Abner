# Abner | Coastal skirmishes
## 1. Overview
Command a force across a 3D coastline. Start with one HQ, 520 metal and 6 power. Choose which deposits to claim, where to build and how many units the grid can support. Train a hover engineer at the fixed HQ or build directly with a walking Command Mech.
The Windows game runs offline. One human faces a computer opponent on three duel maps or up to three independent rivals on two Frontier maps. Guided practice uses a separate match with the same controls and no AI orders or victory deadline.

## 2. Goals
M0 | Package a self-contained x64 client. Embed 40 models, including a Sculta ore seam and mobile shield carrier. Keep the original Blender files and concept images local.
M1 | Make a ten-minute opening playable from either HQ. Give players time to expand before permanent HQ loss. Offer a slower twenty-minute game with abandoned bases.
M1 | Let players inspect the entire map, find units and chain orders. Show capture weights, terrain effects, power needs and the estimated impact of a reinforcement.
M1 | Test strategic zoom, direct selection and group orders at several resolutions. Check production, allied support, AI expansion and rematches across all five maps.

## 3. Strategy and architecture review
Win32 input and local AI feed a common C++ simulation. A fixed 20 Hz clock advances the game independently of rendering. Each map owns its shoreline, heights, surfaces and cached paths. Routes test grid crossings to avoid shortcuts through blocked terrain.
Direct3D 11 draws instanced models, terrain and shadows. Direct2D draws controls. The largest maps use simpler distant terrain. The full map keeps markers, scores and objectives live. Inspect a single unit or hover over a visible encounter to see what the selection can do.

## 4. Data concepts
Maps | Riven Sound, Twin Narrows and Frost Divide contain 12, 18 and 24 deposits. Rust Badlands and Verdant Delta each have 40. Pale salt flats trade vision for speed. Reed beds slow movement, shorten sight and reduce damage taken.
Industry | Each reactor adds 12 power. Producers reserve capacity for the oldest eligible jobs. A paid job keeps its progress during shortages. Additional Tech Cores provide redundancy. Each costs 400 metal and draws 4 power.
Control | Each objective tracks influence per side. The lead over the runner-up sets capture speed. Tied leaders stall. Empty objectives retain ownership. Frontier awards one point per second for each base held without a tie or a stronger challenger.
Timing | Classic and Blitz begin with 500 points. Blitz, Flag and Hill finish at 10:00. Classic allows an HQ or points victory after 10:00. Siege ends on HQ loss after 10:00 or remaining HQ health at 15:00. Frontier ends at 20:00 with development at 65% of Classic speed.

## 5. Roles and permissions
The player controls cyan. AI rivals use the same prices, power, visibility and capture rules. Public objective totals do not reveal individual enemies. The battle preview compares game statistics for visible units. Only the player can add a suggested ally and issue orders.
Artists can edit Sculta source and rebuild the exported GLBs. The game uses geometry, team colors, material tags and motion groups.

## 6. Routes
From deployment choose a map, difficulty, rules and HQ. For Frontier choose one to three AI rivals. Enter practice or deploy. Finishing practice starts a fresh match. The field manual pauses play and explains controls, roles, terrain and objectives.
Pan toward a screen edge or corner. Hold Ctrl to steady the view. M switches map views. Click a friendly marker to zoom in. Q queues orders, I locates idle units and F3 through F5 change stance. A rematch clears orders, selections, scores and harvested scenery.

## 7. Platforms
The native game uses Windows x64, MSVC 2022 and the Windows SDK. Python 3.9 or later packs assets with the standard library. A fresh build works offline with the committed assets. No editor is needed to play.

## 8. Integrations and AI
The packer replaces two records in the exported mesh library. The remaining 38 keep their original data. Separate material roles drive team accents and lighting. The local renderer supplies animation, terrain and effects.
Easy allows more setup time. Medium expands steadily. Hard adds workers and responds to contested objectives. Frontier opponents distribute groups across four mainland bases and island E. Each side tracks its own contacts and budget.

## 9. Notifications and email
The HUD reports recovered metal, power shortages, capture changes and repairs. An order completion alert recalls the finishers. The idle panel lists free units. Hovering over a visible rival shows an estimated outcome and a possible reinforcement. All notifications stay local.

## 10. Milestones
M0 | Check the mesh packer and an independent build from the public file list.
M1 | Validate 90 duels and six Frontier games. Test both HQ types in practice on all five maps. Exercise camera movement, targeting, estimated outcomes, shields, scoring and restart in the Windows client.
M2 | Observe human play across the five landscapes. Tune early income, route legibility, AI pressure and group handling using those sessions.

## 11. Open decisions
Playtests | Do the slower maps give enough time to develop? How closely do the battle estimates match observed outcomes? Are the panning zones comfortable on small screens?
Project owner | Decide packaging, signing and distribution before a wider release. Saved matches, campaigns and network play require separate designs.
