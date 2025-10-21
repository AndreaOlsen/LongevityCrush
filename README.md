# Section 0: Summary

## Working Title: Longevity Crush

### Team Members:
- Andrea Olsen – Developer  
- Tuyen Nguyen – Developer  
- Jeff Sun – Developer

### Concept Statement:
A fast-paced longevity-themed “candy-crush” inspired game where DNA strands, blood drops, and hourglasses align vertically and horizontally—crush your way to 100 points before time crushes you.

---

# Section 1: Gameplay

## Game Progression
The game starts with a 5x5 grid randomly filled with 5 types of longevity-themed items (e.g., DNA strand, hourglass, blood drop, vial, mitochondrion, etc.).

The player swaps adjacent items using two mouse clicks which lead to cancellation (note that the swap would be permitted even if no crush happens after).

When 3 or more identical items align vertically or horizontally, they disappear. Any symbols above the crush would drop down and random items fill the gap at the top.

This process can cause cascades (chain reactions) if new alignments are formed.

The player continues swapping items until a targeted number (e.g. 10) of items has been collected (i.e., matched and cleared).

## Win and Loss Conditions
**Win Condition:** Player matches and clears a total of 100 items. At the end, the game displays a message: "You won in XX seconds!". The winning time may be exhibited at the leaderboard.

**Loss Condition:** If the player is not successful in getting 100 total points in 5 minutes, they lose. At the end, the game displays a message: "You lost =("

## Levels
There are no traditional levels. Optionally, a user can choose a difficulty level, which involves size of grid, number of symbols, length of time, at the starting scene. The entire game is a single timed session.

## Points
Each item cleared counts as one point. The goal is to reach X number of points (depending on difficulty).  
For example, if 3 items of the same type align horizontally, they will disappear and count as 3 points.

## Controls
**Input Method:**

- Players may use the keyboard or mouse click to start the game (spacebar) and play the game again (enter) after their previous game has ended.  
- To play the game, players will use their mouse to select two adjacent blocks/items to swap.  
- When players are at the welcome screen, they can press the space button to begin the game  
- When players are at the infographic / instructions page, they can press the space button  
- To transition from the end game results screen to the leaderboard, they can press the space button

## Game Flow
- **Gameplay Begins:** Grid appears, timer starts, and point counter is set to 0.
- **Player Actions:** Player selects and swaps items; matched items disappear and points are added.
- **Timer** counts up in the top center; point counter updates in real-time in the top right.
- **End Condition:** When 100 items are cleared, or 5 minutes have passed.
- **Victory** with a message with final time (e.g., “You won in 73 seconds”) or loss (“You lost =(”). Leaderboard will be exhibited if winning.

## Graphics
- Each item (DNA, hourglass, etc.) is an uploaded image  
- The grid is an image of a layout with visible row and column labels.

## Physics
We will use physics for movement of items when the items populate in the board. Gravity will be used to move items down when items below it disappear.

---

# Section 2: Feature Set

| Feature | Description | Priority | Assigned to |
|--------|-------------|----------|-------------|
| Grid setup | Set up a grid 5x5. Requires a 2d-array data structure in which each entry contains 1. coordinate on window 2. dimension of grid entry (a region on the window). | High - 1 | Jeff Sun |
| Symbol image initialization | Randomly (may be biased, optional) allocate longevity symbols onto the grid at specific coordinates. Requires an algorithm to uniformly generate symbols and feed to each entry. | High - 1 | Andrea Olsen |
| Matching logic | Monitoring whether cancellation happens after the user's action (separate for horizontal and separate for vertical). ch algorithm to detect cancellation. | High - 1 | Tuyen Nguyen |
| Timer | Initialize and update when the game starts. Governs the game terminating condition. | High - 2 | Tuyen Nguyen |
| Score tracking | Initialize when the game starts. Update according to the number of symbols crushed throughout the game. Exhibit at the leaderboard when the game terminates. | High - 2 | Andrea Olsen |
| User input logic | Monitor the location of a “first” mouse click; determine the corresponding grid entry; highlight the grid entry | High - 2 | Jeff Sun |
| Swap items | Monitor the location of a “second” mouse click that happens after “first” mouse click; determine the corresponding grid entry and make a swap with “first” grid entry (it would be permitted even there is no crush happens but it would be rejected if two symbols are not adjacent) | High - 2 | Andrea Olsen |
| Candy crush | Monitor when at least 3 same symbols in a row/vertical are found to be adjacent; crush symbols and update the score tracking | Medium - 3 | Tuyen Nguyen |
| Falling physics | When the symbol is absent due to being crushed, all the symbols above would shift down to refill the “hole”. | Medium - 3 | Tuyen Nguyen |
| Refilling items strategy | Randomly generate refilling symbols at the top of the grid after a falling happens. | Medium - 3 | Andrea Olsen |
| Infographic screen with command keys | A separate screen that has information on how to play the game, e.g. the keys required to start the game. | Medium - 3 | Andrea Olsen |
| Cascade matching logic | Handle the potential cascade matching after initial cancellation and refilling. | Medium - 3 | Jeff Sun |
| End game conditions | Game ends when the time runs out (5 minutes) and the user is not able to meet the point requirement of 100 pts (user loses) or when the user meets the requirement of 100 pts. | Low - 4 | Andrea Olsen |
| End screen result | Printed out “You won =)” or “You lost =(” on a black screen. Shown before the leaderboard screen for several seconds. | Low - 4 | Andrea Olsen |
| Leaderboard screen | A leaderboard (background) with all the existing trials shown. The trials are ranked based on speed of game completion, where the fastest are shown on the top. | Low - 4 | Tuyen Nguyen |
| Data saving/reading | Leaderboard data would be saved and read according to a static log under some directory. Sync with the new leaderboard after a trial. | Low - 4 | Tuyen Nguyen |
| Starting screen | Screen before the game starts with a welcome message and prompt to press the space button to start. Options for higher difficulty (i.e., shorter length of the time and larger size of grid). Transitions to game upon pressing the space button. | Low - 4 | Jeff Sun |
| Background music | Playing a musical track all throughout the game. Looping it to start anew once music is over. | Low - 4 | Jeff Sun |
| Sound effects | Briefly after any cancellation; when seeing winning scene; when seeing losing scene | Low - 4 | Jeff Sun |

---

# Section 3: Timeline

| Week | Andrea | Jeff | Tuyen |
|------|--------|------|--------|
| 1 - By Monday 26th of May | Symbol image initialization<br>Score tracking.<br>Swap items logic | Grid setup<br>User input logic | Matching logic<br>Timer |
| 2 - By Sunday 1 of June | Refilling items strategy<br>Infographic with command keys<br>End game conditions (end screen) | Cascade matching logic | Row/Column Destruction<br>Item falling by gravity |
| 3 - By Thu 5th of June | End game conditions<br>End screen result | Starting scene<br>Background music<br>Sound effect  | Leaderboard Screen |

---

# Section 4: Disaster Recovery

## Andrea
- Prioritize weekends towards working on the algorithms  
- Attend conceptual OH with Adam and Jedi to ask questions  
- Notify Jeff and Tuyen about the fall-back early enough  
- Pause other commitments to reach the deadline

## Jeff
- Prioritize on fixing core functionality (Grid setup, User input logic). If delayed, the additional layouts (starting scene/leaderboard), BGM, and sound effects become optional.  
- Communicate with teammates to exchange assignment  
- Reach out for help in OH

## Tuyen
- Reach out to team members and update them on current progress  
- Reach out to instructors and TAs if need any help  
- Attend conceptual OH  
- Prioritize meeting deadlines on the project
