# Sound Rescue roadmap

## Now — Plan the standalone game

- [x] Create the repository and map the PHOSPHOR source.
- [ ] Identify what to keep and what to change from the current game.
- [ ] Decide which changes belong in the first standalone release and which can wait.

## Game changes

### Tourist helicopters

Each tourist helicopter carries three people. Introduce the encounter in two stages.

1. **Gawkers.** A helicopter crosses the sky, follows the player for a short time to watch the rescue, then flies away. The pilot has to avoid it. Give the player room to evade, especially while hovering with someone on the line.
2. **Bird strike.** In later sorties a bird hits the tourist helicopter. The wreckage and all three occupants fall into the Sound. The player now has three more people to rescue near the wreck.

### Proposed Arcade progression

PHOSPHOR starts every sortie with 24 people. With six seats, rescuing everyone takes at least four deliveries. Give players a first win in one trip, then introduce a return trip and finally a flying hazard.

Keep the original opening trio. Day one stretches the afternoon to fit the longer training sequence. Each row highlights the main challenge. Birds, weather and tourist flights can come and go. Free Play stays unchanged.

**People** includes everyone to save. On crash sorties the count shows the starting roster plus the three new survivors. **Trips** is the minimum number of six-seat deliveries for a perfect sortie.

#### Day 1 — Learn the route

| # | Light | People | Trips | Main challenge |
| ---: | --- | ---: | ---: | --- |
| 1 | Early morning | 6 | 1 | Six swimmers, clear skies, no birds |
| 2 | Morning | 8 | 2 | Four swimmers and two rafts with two people each, no birds |
| 3 | Midday | 12 | 2 | Swimmers and rafts, occasional lone gull |
| 4 | Early afternoon | 12 | 2 | Capsized sailboat, swimmers on opposite sides |
| 5 | Afternoon | 12 | 2 | First gawker follows briefly and leaves, no birds or timers |
| 6 | Afternoon | 14 | 3 | First countdowns in clear weather |
| 7 | Late afternoon | 16 | 3 | Burning fishing boat, crew jumps as it sinks |
| 8 | Sunset | 16 | 3 | Gawker returns in light wind and leaves safely |
| 9 | Twilight | 12 | 2 | Find swimmers and rafts in fading light |
| 10 | Night | 10 | 2 | Searchlight practice in calm water |

#### Day 2 — Respond to changing conditions

| # | Light | People | Trips | Main challenge |
| ---: | --- | ---: | ---: | --- |
| 11 | Dawn | 16 | 3 | Follow flares through fog |
| 12 | Early morning | 18 | 3 | Avoid goose formations, no tourist traffic |
| 13 | Morning | 15 + 3 = 18 | 3 | First tourist bird strike in clear skies, two emergencies possible |
| 14 | Midmorning | 20 | 4 | Sinking ferry, eight passengers |
| 15 | Noon | 20 | 4 | Strong wind and rough water |
| 16 | Afternoon | 18 + 3 = 21 | 4 | Frequent birds, tourist crash adds a fourth trip |
| 17 | Late afternoon | 24 | 4 | Thunderstorm over the rescue route |
| 18 | Sunset | 21 + 3 = 24 | 4 | Tourist crash can become the third simultaneous emergency |
| 19 | Twilight | 20 | 4 | Wind and rain, gawker flies away safely |
| 20 | Night | 21 + 3 = 24 | 4 | Storm, sinking ferry and tourist crash under searchlight |

#### Timing and scoring

- Randomize sites from sortie 3 within each sortie’s mix. Keep the six opening swimmers close enough for a short first flight.
- Disable survivor countdowns for sorties 1–5. Allow one timed emergency in 6–12, two in 13–17 and three from 18 onward.
- Schedule one visible strike on each marked sortie while rescues remain. Wait for an available emergency slot and clear water in view. The three occupants count as one emergency. Start their timers only after they surface and are within normal rescue range.
- Add the three to the remaining count on impact. Count them toward losses, completion and Perfect Sortie scoring. A departing helicopter adds nobody. Use the actual roster throughout, replacing the fixed 24-person assumption.
- After sortie 20, propose endless sorties with randomized advanced conditions.

#### Playtest priorities

Check that players can finish the opening flight in one trip and need two for sortie 2. Verify that two rafts move independently. Watch whether players can evade a gawker without dropping a rider and see where the occupants splash down. Confirm that the first crash still fits three trips with careful routing and that sortie 16 requires four. Test a strike while the player has a full cabin and verify there is time to unload and return.

## Future RNET distribution

Target **64 KiB (65,536 bytes) or less compressed** for the complete Sound Rescue package transferred between RNET devices, including game assets and package metadata. Measure the final Raspberry Pi package once a build exists.

The player should be able to receive Sound Rescue, launch it from RNET and return to the RNET interface on exit. Amber8 should already be available on the receiving device. Amber8 is currently header-only, so sharing its rendering code will require a host interface or another packaging approach.

Explore a Raspberry Pi build for RNET using a common CPU baseline and compatible OS libraries across models. Decide supported architectures, transfer protocol and launch integration later.

## After Amber8 RC1 — Proposed milestones

1. **Import the game.** Choose a PHOSPHOR revision and capture reference flights before separating the game from the clock.
2. **Port to Amber8.** Verify both modes against the reference flights. Use the [porting notes](PORTING.md) to track dependencies and checks.
3. **Playtest the first release.** Check the approved changes alongside the original rescue mechanics. Record desktop and Raspberry Pi results separately.
