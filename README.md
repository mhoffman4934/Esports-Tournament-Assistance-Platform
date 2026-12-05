# Esports Tournament Handler

Esports Tournament Handler is a C++17 console application for organizers running small solo or team tournaments. 
The handler supports player and team registration, match scoring, bracket creation, seeding, match history, participant audit support, internal report generation, file management, performance benchmark testing and logging, demo simulation, and multi-save persistence across files. 
Both divisions include a playable five-entrant demo.

## Project Goal

A user should be able to enter each result once, see who plays next, and resume the event between rounds. Qualifier scores establish the playoff seeds. Once playoffs begin, each score determines who advances.
Player, Team, and Match details should be validated and persistent in the save file. 
Seamless loading and backup of files through the menu should occur.
Proper match handling through LinkedQueue should allow the user to manipulate brackets and details easily
Automatic seeding 
Register entrants → Schedule qualifiers → Record scores → Seed playoffs → Play the final


## Five-Team Demo
Start with a fresh practice.txt. Enter 0 to return from any submenu to the main menu.
1. Choose 9 Demo/Seed → 2 Seed Team Division. The demo registers five teams with five named players each. Match #1 is already a 2-2 draw. Match #2 is Copper Comets (#103) against Quartz Kites (#104).
2. Choose 5 Matches/Playoffs → 2 Score Next Match and enter 3-1. Open 6 Reports → 1 Standings. Copper now has one win, 3 points, and a score difference of +2. Quartz has one loss, 0 points, and a difference of −2.
3. Choose 5 Matches/Playoffs → 3 Start Playoffs and enter 5. The top three seeds get an opening bye. Stay in that submenu and choose 2 Score Next Match four times, entering 2-0 each time.
4. Open 6 Reports → 5 Playoff Bracket. The champion should be #103 Copper Comets. Choose 0 Save and Exit from the main menu, reopen practice.txt with the program, and check the bracket again.


## Application Architecture
 Menu and Submenu Choices

Enter a number and press Enter. Every submenu uses `0` for **Back**. At the main menu, `0` means **Save and Exit**. Some labels change when the entrants are teams. Both versions appear below where they differ.

| Main menu choice | Numbered submenu choices |
| --- | --- |
| **1 Register** | `1` Add Solo Player · `2` Add Team · `3` Add Player to Team |
| **2 Search/View** | `1` By Participant ID / By Team ID · `2` By Name / By Team Name · `3` All Entrants / All Teams and Rosters · `4` By Match ID |
| **3 Update** | `1` Rename Participant / Rename Team · `2` Change Role or Roster Size / Change Roster Size |
| **4 Delete/Cancel** | `1` Delete Participant / Delete Team · `2` Cancel Qualifier |
| **5 Matches/Playoffs** | `1` Schedule Qualifier · `2` Score Next Match · `3` Start Playoffs · `4` View Next Match |
| **6 Reports** | `1` Standings · `2` Match History · `3` Participant History / Team History · `4` Scheduled Matches · `5` Playoff Bracket · `6` Preview Qualifier Score |
| **7 Files** | `1` Save · `2` Load/Reload · `3` Export/Backup · `4` File Status |
| **8 Performance** | `1` Run Benchmarks and Save Timing Log |
| **9 Demo/Seed** | `1` Seed Solo Division · `2` Seed Team Division |
| **0 Save and Exit** | Writes the active tournament to its save file and closes the program. |

**Preview Qualifier Score** shows projected standings using a copy. Use **Score Next Match** to make the result official. Reloading over unsaved edits asks you to type `RELOAD`. Replacing a tournament that already has entrants with a demo asks for `REPLACE`.

## Assumptions
- Local use. One organizer uses one running instance per save file. Choose an existing, writable folder and a separate filename for each event.
- Division and IDs. The first registration sets the division to solo or team. Entrant IDs are positive and unique within the event. In a team division, matches use team IDs, and each roster player ID can appear on only one team.
- Roster input. Names and roles are nonblank, single-line text. A team can start with unnamed spots. Its declared size must be at least one and large enough for all named players.
- Match input. The organizer chooses qualifier pairings between two different registered entrants. Enter nonnegative whole-number scores in displayed left-right order, such as 3-1. The program scores the front of the queue, and each match accepts one official result.

## Data	Where it lives	How the program uses it

-Registered entrants	unordered_map<int, OwningPtr<Participant>> participants	The key is a team or solo player ID.  

-The owning pointer keeps that entrant alive. Searching for team 103 retrieves the Copper Comets.  

-A team's roster	deques<Player> members inside Team.  

-Adding a member copies the player into an open roster spot or grows a full roster by one. The team earns the standings points.  

-Matches and scores	map<int, OwningPtr<Match>> matches	Each match stores its ID, two opponent IDs, a round, and an optional<Result>.   

-An empty result means the match is unplayed. A qualifier with a recorded 0-0 is a draw.  

-Pending schedule	LinkedQueue<int> scheduledMatchIds	Each node holds a match ID. Scheduling adds it to the back. Scoring takes the next ID from the front. Completed matches remain in the map for history.  

-Qualifier standings	BinarySearchTree<RankingRecord> rankings	Each entrant holds its own ranking record. The tree keeps a copy ordered by points, then score difference, then entrant ID.  

## Persistence File Format

**Files → Save** and **Save and Exit** write a plain-text snapshot. **Files → Export/Backup** writes a separate file such as `practice.txt.backup`. The current format uses one record per line. Fields are separated by spaces, and the writer encloses names and roles in double quotes.

| Record as written | Meaning |
| --- | --- |
| `ESPORTS 2` | Required first line of a current-format save. |
| `PLAYER id "name" "role"` | Registers a solo entrant. |
| `TEAM teamId "name" rosterSize` | Registers a team and its declared roster size. |
| `MEMBER teamId playerId "name" "role"` | Adds a named player to a previously registered team. |
| `QUALIFIER matchId leftId rightId` | Schedules two registered entrants. Qualifier IDs increase and may have gaps after cancellations. |
| `SCORE matchId leftScore-rightScore` | Finishes the next scheduled match. Its ID must match the front of the queue. |
| `PLAYOFFS fieldSize` | Seeds the bracket from the qualifier standings and generates the opening playoff matches. Later scores generate subsequent rounds. |
| `# description` | Optional human-readable match summary. The version 2 loader skips lines whose first token is `#`. |
| `END` | Required final record. |


## Recording a Qualifier
In the demo,  'recordNextResult()'  reads ID 2 at the front of the queue and finds that match in the map. The match supplies opponent IDs 103 and 104. After validating the 3-1 score, the tournament updates both teams' records, replaces their entries in the standings tree, removes 2 from the queue, and stores the result inside match #2.


## Tournament Rules
- The first registration sets the division to solo or team. In a team event, schedule matches using the two team IDs. Each named player can appear on one team roster.
- A qualifier win earns 3 points, a draw 1 point per entrant, and a loss 0. Ties in points go to the higher cumulative score difference (scored minus conceded), then the lower entrant ID.
- Finish or cancel pending qualifiers before starting playoffs. Choose a field size from 2 through the number of registered entrants. The highest seeds get any opening byes. Each round pairs the highest and lowest seeds eligible to play.
- Playoff matches require a winner. A playoff result advances the winner and leaves the qualifier standings fixed. The winner of the final is the champion.


## Saving and Loading
Files → Save and Save and Exit write a plain-text snapshot. Files → Export/Backup writes a separate file such as practice.txt.backup. The excerpt below shows the team, roster, and score records for the demo after match #2.

TEAM 103 "Copper Comets" 5
MEMBER 103 1011 "Delta" "Flex"

TEAM 104 "Quartz Kites" 5
QUALIFIER 2 103 104
SCORE 2 3-1

MEMBER 103 attaches Delta to the Copper Comets.
QUALIFIER 2 identifies the teams in match #2, and SCORE 2 records its result in left-right order.
A complete save starts with ESPORTS 2 and ends with END. Loading replays the records to rebuild the rosters, schedule, standings, and playoff bracket.


## Where to Find the Code
- Menu and tournament flow — [Menu.cpp](Menu.cpp) and [Tournament.cpp](Tournament.cpp)
- Player, team, and match classes — [Participants.h](Participants.h) and [MatchFormat.h](MatchFormat.h)
- Queue and tree operations — [LinkedQueue.tpp](LinkedQueue.tpp) and [BinarySearchTree.tpp](BinarySearchTree.tpp)
- Saving and loading — [TournamentFile.cpp](TournamentFile.cpp)
  

## Verification and Testing
### Ranking Tests

Run the ranking tests from the source folder. They check integer limits and confirm that a rejected score leaves the same match available for a retry. 
A successful run exits silently.

g++ -std=c++17 tests/RankingRecordTests.cpp Participants.cpp MatchFormat.cpp Tournament.cpp -o ranking-tests
./ranking-tests


## Engineering Concepts Demonstrated

- **Encapsulation.** `Team::setRosterSize()` checks how many players are already named before accepting a smaller roster.
- **Inheritance and polymorphism.** `Player` and `Team` share the `Participant` interface. The scorer calls the virtual `allowsDraw()` function on a `Match`. A qualifier (`PoolPlay`) accepts a tie, while `Elimination` and `Final` require a winner.
- **Templates and ordering.** `LinkedQueue<T>` processes match IDs in first-in, first-out order. The tree uses `RankingRecord::operator<` when inserting records, so an in-order traversal lists the highest-ranked entrants first.
- **Hashing and ordered maps.** The participant `unordered_map` supports average constant-time lookup by ID. The match `map` visits matches in ascending ID order when writing history to a save.
- **Ownership and lifetime.** `OwningPtr<T>` is the project's name for `std::unique_ptr<T>`. Scheduling moves ownership of a match into the map. Canceling an unplayed qualifier erases that entry and automatically destroys the match.
- **Enumerations.** `EntryKind` identifies a player or team. `MatchKind` identifies a qualifier, elimination match, or final and lets the scorer choose between updating standings and advancing a winner.

## Installation and Running

From the folder containing main.cpp, build with a C++17 compiler. The program uses the C++ standard library.


### Windows PowerShell with MinGW-w64

g++ -std=c++17 main.cpp Menu.cpp Participants.cpp MatchFormat.cpp Tournament.cpp TournamentFile.cpp TournamentTools.cpp -o esports.exe
.\esports.exe practice.txt


### Linux, macOS, or WSL with g++
g++ -std=c++17 *.cpp -o esports
./esports practice.txt

The filename is optional. With no argument, the program uses tournament.txt in the current directory. A new filename starts an empty event. Opening an existing file resumes that tournament.

## Links
--https://www.youtube.com/@MarcinHoffman-CS
--www.linkedin.com/in/marcin-hoffman-935423282
