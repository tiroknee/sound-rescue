# Sound Rescue roadmap

## Now — Plan the standalone game

- [x] Create the repository and map the PHOSPHOR source.
- [ ] Identify what to keep and what to change from the current game.
- [ ] Decide which changes belong in the first standalone release and which can wait.

## Game changes

### Faster opening sorties (proposed for Arcade)

PHOSPHOR starts every sortie with 24 people. With six seats, rescuing everyone takes at least four deliveries. Give players a first win in one trip, then introduce a return trip and finally a flying hazard.

| Sortie | Light | People | Rescue sites | Birds | Minimum trips to save everyone |
| --- | --- | ---: | --- | --- | ---: |
| 1 | Early morning | 6 | Six swimmers | None | 1 |
| 2 | Morning | About 8 | Four swimmers and two rafts carrying two people each | None | 2 |
| 3 | Midday | 12 | Mix of swimmers and raft passengers, split to decide | Occasional lone bird | 2 |

Keep the six-seat capacity. The second sortie uses the existing two-person raft as a starting point. Leave Free Play unchanged for this proposal.

**Playtest:** Time the first win against PHOSPHOR. Check that a new pilot can find all six swimmers on one flight, that sortie 2 prompts a return for the remaining survivors, and that the first bird appears alone in sortie 3.

**Implementation note:** Make completion, survivor counts and Perfect Sortie bonuses use each sortie’s roster. Support two independent rafts in the same sortie.

## After Amber8 RC1 — Proposed milestones

1. **Import the game.** Choose a PHOSPHOR revision and capture reference flights before separating the game from the clock.
2. **Port to Amber8.** Verify both modes against the reference flights. Use the [porting notes](PORTING.md) to track dependencies and checks.
3. **Playtest the first release.** Check the approved changes alongside the original rescue mechanics. Record desktop and Raspberry Pi results separately.
