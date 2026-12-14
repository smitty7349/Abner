# 0005 | Frontier, command previews and the public build

The player requested longer games, distinct landscapes, optional rival counts, a guided introduction, group orders and combat estimates. This extends decisions 0001 through 0004. The native Windows stack and offline scope remain in force.

## Map and match rules

Riven Sound, Twin Narrows and Frost Divide share five duel modes. The two larger maps automatically select Frontier. Each starts with one human and one to three independent AI sides. The game uses a public influence score per objective and separate visibility per side. Only the lead over the second-place strength affects progress. A draw uses a separate result from any player index.

A 20-minute clock, 65% economy and production speed, and recovering HQs give players time to develop. Each controlled ruin earns a point per second. Fractional points count toward the result. Neutral structures mark the site without contributing units or sight. A protected footprint prevents new construction through the ruins. Starting sites and resources are mirrored. The third player leaves one corner unoccupied.

## Command and feedback

A unit can keep 24 movement or work orders. Patrol and escort orders can be indefinite. The idle panel and completion alert serve different needs. The former lists available units. The latter finds recent finishers even if the player missed the last step. Stances preserve the queue.

The preview compares the estimated time to defeat a visible target with the selected group's projected endurance. It shares the combat damage calculation and counts each visible shield pool once. Hidden contacts and third parties have no effect. Defender support within 14 map units and suggested idle units within 45 are initial tuning choices. The percentage is a heuristic at contact. It has no influence on combat resolution. Adding a unit always takes explicit player input.

## Assets and publication

The player authorized a first source push to the existing public nocode branch of smitty7349/Abner. This supersedes the initial local-only source restriction in 0001. It does not publish a binary release. The original Blender projects, their packed references and local build products stay excluded. The default compiler path reads an exported geometry library and two Sculta GLBs. Editable Sculta source, geometry recipes and rendered studies accompany the project. A fresh checkout can build without either modeling tool.
