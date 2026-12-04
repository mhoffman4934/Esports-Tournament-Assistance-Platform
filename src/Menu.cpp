#include "Menu.h"
#include "TournamentTools.h"

#include <deque>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

using namespace std;

namespace {
class EndOfInput {};

///////////////////////////////////////////////////
							// Read a full line so names can contain spaces.
string readLine(const string& prompt) {
    cout << prompt << flush;
    string line;

    if (!getline(cin, line)) {
        throw EndOfInput{};
    }

    return line;
}

///////////////////////////////////////////////////
							// Retry if the line contains extra text or an invalid integer.
int readInteger(const string& prompt) {
    for (;;) {
        istringstream fields(readLine(prompt));
        int value;
        char extra;

        if ((fields >> value) && !(fields >> extra)) {
            return value;
        }

        cout << "Enter one whole number.\n";
    }
}

///////////////////////////////////////////////////
														// Center the menu title and give each choice its own numbered line.
int readMenuChoice(const char* titlePtr, initializer_list<const char*> choices, const char* zeroLabelPtr) {
    constexpr char dashes[] = "============";
    cout << "\n<" << dashes << titlePtr << dashes << ">\n";
    int number = 1;

    for (const char* labelPtr : choices) {
        cout << number++ << ": " << labelPtr << '\n';
    }

    cout << "0: " << zeroLabelPtr << '\n';
    return readInteger("> ");
}

///////////////////////////////////////////////////
										// Use the score input operator and prompt again after a bad score.
Result readResult() {
    for (;;) {
        cout << "Score in displayed order (example 3-1): " << flush;
        Result score;

        if (cin >> score) {
            return score; // Friend extraction operator.
        }

        if (cin.eof() || cin.bad()) {
            throw EndOfInput{};
        }

        cin.clear(); // The operator already consumed the malformed line.
        cout << "Use two nonnegative whole numbers separated by a hyphen.\n";
    }
}

///////////////////////////////////////////////////
													// Send an unknown choice back to the submenu's error handler.
[[noreturn]] void invalidChoice() { throw invalid_argument("Choose a listed menu number."); }

///////////////////////////////////////////////////
													// [Memory] Borrow the entrants' names so a match stays on one line.
void showMatch(const Tournament& event, const Match& match) {
    const auto& left = event.getParticipant(match.getLeftId());
    const auto& right = event.getParticipant(match.getRightId());

    if (event.isTeamEvent()) {
        match.printWithOpponents(cout, left.getName(), right.getName()) << '\n';
    } else {
        cout << match << "  (" << left.getName() << " vs " << right.getName() << ")\n";
    }
}

///////////////////////////////////////////////////
													// The winner's tournament ID and name fit on the bracket's last line.
void showChampion(const Tournament& event) {
    if (auto id = event.getChampionId()) {
        const auto& winner = event.getParticipant(*id);

        if (event.isTeamEvent()) {
            cout << "Champion: #" << *id << ' ' << winner.getName() << '\n';
        } else {
            cout << "Champion: " << winner << '\n';
        }
    }
}

///////////////////////////////////////////////////
													// Print qualifier totals in the order supplied by the ranking tree.
void showStandings(const Tournament& event, const deque<RankingRecord>& rows) {
    if (rows.empty()) {
        cout << "No participants registered.\n";
        return;
    }

    cout << "Rank | " << (event.isTeamEvent() ? "Team" : "Participant")
         << " | W-D-L | Score difference | Points\n";
    size_t rank = 0;

    for (const auto& row : rows) {
        const auto& participant = event.getParticipant(row.getParticipantId());
        cout << ++rank << " | #" << participant.getId() << ' ' << participant.getName() << " | "
             << row.getWins() << '-' << row.getDraws() << '-' << row.getLosses()
             << " | " << row.getDifference() << " | " << row.getPoints() << '\n';
    }
}

///////////////////////////////////////////////////
													// Show completed matches for one entrant or the whole tournament.
void showHistory(const Tournament& event, optional<int> filter) {
    if (filter) {
        event.getParticipant(*filter);
    }

    bool found = false;

    for (int id : event.getMatchIds()) {
        const Match& match = event.getMatch(id);

        if (match.getResult() && (!filter || match.involves(*filter))) {
            showMatch(event, match);
            found = true;
        }
    }

    if (!found) {
        cout << "No completed matches for this report.\n";
    }
}

///////////////////////////////////////////////////
												// Show each playoff round, opening byes, and the champion.
void showBracket(const Tournament& event) {
    if (!event.getPlayoffSize()) {
        cout << "Playoffs have not started.\n";
        return;
    }

    cout << "Playoff field: " << event.getPlayoffSize()
         << ". Highest remaining seed faces the lowest each round.\n";
    const auto byes = event.getOpeningByes();

    if (!byes.empty()) {
        cout << "Opening-round byes:";

        for (int id : byes) {
            cout << " #" << id << ' ' << event.getParticipant(id).getName();
        }

        cout << '\n';
    }

    for (int id : event.getMatchIds()) {
        const Match& match = event.getMatch(id);

        if (match.getKind() != MatchKind::Qualifier) {
            showMatch(event, match);
        }
    }

    showChampion(event);
}
}

///////////////////////////////////////////////////
									// [Memory] Move the chosen save path into the menu.
Menu::Menu(filesystem::path file) : primaryFile(move(file)) {}

///////////////////////////////////////////////////
													// Run a submenu action and let the user retry after an error.
template <class Handler>
void Menu::submenu(const char* titlePtr, initializer_list<const char*> choices, Handler handlerPtr) {
    for (;;) {
        const int choice = readMenuChoice(titlePtr, choices, "Back");

        if (choice == 0) {
            return;
        }

        try {
            (this->*handlerPtr)(choice);
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    }
}

///////////////////////////////////////////////////
										// Register an entrant or attach a named player to an existing team.
void Menu::registerEntry(int choice) {
    if (choice == 3) {
        if (!event.isTeamEvent()) {
            throw logic_error("Add a team in a team tournament first.");
        }

        const int teamId = readInteger("Team ID: ");
        const Team& team = event.getTeam(teamId);
        cout << "Adding a player to " << team.getTeamName() << ".\n";
        const int playerId = readInteger("Player ID: ");

        if (playerId <= 0) {
            throw invalid_argument("Player ID must be positive.");
        }

        const auto playerName = readLine("Player Name: ");
        const auto role = readLine("Player Role: ");
        event.addTeamMember(teamId, Player(playerId, playerName, role));
        hasUnsavedChanges = true;
        cout << "Updated " << team << '\n';
        return;
    }

    if (choice != 1 && choice != 2) {
        invalidChoice();
    }

    const bool registeringTeam = choice == 2;

    if (!registeringTeam && event.isTeamEvent()) {
        throw logic_error("Choose 3: Add Player to Team to register a member of an existing team.");
    }

    if (registeringTeam && event.getParticipantCount() && !event.isTeamEvent()) {
        throw logic_error("This tournament is registered for solo players.");
    }

    const int id = readInteger(registeringTeam ? "Team ID: " : "Player ID: ");

    if (id <= 0) {
        throw invalid_argument(registeringTeam ? "Team ID must be positive." : "Player ID must be positive.");
    }

    const auto name = readLine(registeringTeam ? "Team Name: " : "Display name: ");

    // [Memory] The tournament takes ownership of the entrant created in either branch.
    if (registeringTeam) {
        event.addParticipant(make_unique<Team>(id, name, readInteger("Starting roster size: ")));
    } else {
        event.addParticipant(make_unique<Player>(id, name, readLine("Player role: ")));
    }

    hasUnsavedChanges = true;
    cout << "Registered " << event.getParticipant(id) << '\n';

    if (registeringTeam) {
        cout << "Choose 3: Add Player to Team to enter the roster.\n";
    }
}

///////////////////////////////////////////////////
														// Look up an ID or a name without changing the tournament.
void Menu::search(int choice) const {
    const bool teams = event.isTeamEvent();

    if (choice == 1) {
        const auto& participant = event.getParticipant(readInteger(teams ? "Team ID: " : "Participant ID: "));
        cout << participant << '\n';
    } else if (choice == 2 || choice == 3) {
        const auto needle = choice == 2 ? readLine(teams ? "Part of Team Name: " : "Part of display name: ") : "";
        const auto ids = event.findByName(needle);

        for (int id : ids) {
            cout << event.getParticipant(id) << '\n';
        }

        if (ids.empty()) {
            cout << "No matching participants.\n";
        }
    } else if (choice == 4) {
        showMatch(event, event.getMatch(readInteger("Match ID: ")));
    } else {
        invalidChoice();
    }
}

///////////////////////////////////////////////////
													// Send edits through the participant's validated setters.
void Menu::update(int choice) {
    if (choice != 1 && choice != 2) {
        invalidChoice();
    }

    const bool teams = event.isTeamEvent();
    const int id = readInteger(teams ? "Team ID: " : "Participant ID: ");
    const auto& participant = event.getParticipant(id);
    cout << participant << '\n';

    if (choice == 1) {
        event.renameParticipant(id, readLine(teams ? "New Team Name: " : "New display name: "));
    } else {
        const string prompt = participant.getKind() == EntryKind::Player
            ? "New player role: " : "New roster size: ";
        event.updateDetail(id, readLine(prompt));
    }

    hasUnsavedChanges = true;
    cout << "Updated " << participant << '\n';
}

///////////////////////////////////////////////////
														// Delete an entrant or cancel a qualifier through the tournament.
void Menu::remove(int choice) {
    const bool teams = event.isTeamEvent();

    if (choice == 1) {
        event.removeParticipant(readInteger(teams ? "Team ID to delete: " : "Participant ID to delete: "));
    } else if (choice == 2) {
        event.cancelQualifier(readInteger("Unplayed qualifier ID to cancel: "));
    } else {
        invalidChoice();
    }

    hasUnsavedChanges = true;

    if (choice == 1) {
        cout << (teams ? "Team deleted.\n" : "Participant deleted.\n");
    } else {
        cout << "Qualifier canceled.\n";
    }
}

///////////////////////////////////////////////////
														// Schedule qualifiers, enter results, or start the playoff bracket.
void Menu::matches(int choice) {
    switch (choice) {
        case 1: {
            const bool teams = event.isTeamEvent();
            const int left = readInteger(teams ? "First Team ID: " : "First participant ID: ");
            const int right = readInteger(teams ? "Second Team ID: " : "Second participant ID: ");
            int id = event.scheduleQualifier(left, right);
            hasUnsavedChanges = true;
            showMatch(event, event.getMatch(id));
            break;
        }

        case 2: {
            showMatch(event, event.getNextMatch());
            const Result score = readResult();
            event.recordNextResult(score);
            hasUnsavedChanges = true;
            cout << "Recorded " << score << ".\n"; // Friend insertion operator.
            showChampion(event);
            break;
        }

        case 3: {
            showStandings(event, event.getStandings());
            const int size = readInteger("Number of top seeds to admit: ");

            if (size < 2) {
                throw invalid_argument("At least two seeds are required.");
            }

            event.startPlayoffs(static_cast<size_t>(size));
            hasUnsavedChanges = true;
            showBracket(event);
            break;
        }

        case 4:
            showMatch(event, event.getNextMatch());
            break;
        default:
            invalidChoice();
    }
}

///////////////////////////////////////////////////
														// Choose standings, history, the schedule, the bracket, or a score preview.
void Menu::reports(int choice) const {
    switch (choice) {
        case 1:
            cout << "Qualifier standings: win 3, draw 1, loss 0. Ties use score difference, then ID.\n";
            showStandings(event, event.getStandings());
            break;
        case 2:
            showHistory(event, nullopt);
            break;
        case 3:
            showHistory(event, readInteger(event.isTeamEvent() ? "Team ID: " : "Participant ID: "));
            break;
        case 4: {
            const auto ids = event.getSchedule();

            if (ids.empty()) {
                cout << "The match queue is empty.\n";
            }

            for (int id : ids) {
                showMatch(event, event.getMatch(id));
            }

            break;
        }

        case 5:
            showBracket(event);
            break;
        case 6: {
            const Match& next = event.getNextMatch();

            if (next.getKind() != MatchKind::Qualifier) {
                throw logic_error("Standings previews require a scheduled qualifier.");
            }

            showMatch(event, next);
            auto preview = event.previewNextQualifier(readResult());
            cout << "Projected qualifier standings (official score unchanged):\n";
            showStandings(event, preview);
            break;
        }

        default:
            invalidChoice();
    }
}

///////////////////////////////////////////////////
												// Replace the live event only after the entire save file loads.
void Menu::loadPrimary() {
    if (!filesystem::exists(primaryFile)) {
        throw runtime_error("No primary save exists yet.");
    }

    // [Memory] After a successful load, move the new event in and release the old one.
    try {
        event = loadTournament(primaryFile);
    } catch (const exception& e) {
        canSavePrimary = false;
        fileStatus = string("Load failed: ") + e.what();
        throw;
    }

    hasUnsavedChanges = false;
    canSavePrimary = true;
    fileStatus = "Loaded " + primaryFile.string();
    cout << fileStatus << " (" << event.getParticipantCount() << " participants, "
         << event.getScheduledCount() << " scheduled).\n";
}

///////////////////////////////////////////////////
													// Write the current event and clear the unsaved flag after success.
void Menu::savePrimary() {
    if (!canSavePrimary) {
        throw runtime_error("Primary file failed to load. Use Export/Backup, or repair it and reload.");
    }

    saveTournament(event, primaryFile);
    hasUnsavedChanges = false;
    fileStatus = "Saved " + primaryFile.string();
    cout << fileStatus << ".\n";
}

///////////////////////////////////////////////////
												// Offer an explicit save, reload, backup, and file status.
void Menu::files(int choice) {
    switch (choice) {
        case 1:
            savePrimary();
            break;
        case 2:
            if (hasUnsavedChanges && readLine("Discard unsaved changes and reload? Type RELOAD: ") != "RELOAD") {
                cout << "Kept current tournament.\n";
                return;
            }

            loadPrimary();
            break;
        case 3: {
            auto backup = primaryFile;
            backup += ".backup";
            saveTournament(event, backup);
            cout << "Exported " << backup.string() << ".\n";
            break;
        }

        case 4:
            cout << "Primary file: " << primaryFile.string() << "\nLast primary action: " << fileStatus
                 << "\nUnsaved changes: " << (hasUnsavedChanges ? "yes" : "no")
                 << "\nPrimary save enabled: " << (canSavePrimary ? "yes" : "no") << '\n';
            break;
        default:
            invalidChoice();
    }
}

///////////////////////////////////////////////////
											// Run the benchmarks on separate data and write the timing log.
void Menu::performance(int choice) const {
    if (choice != 1) {
        invalidChoice();
    }

    runBenchmarks(primaryFile.parent_path() / "performance.csv", cout);
}

///////////////////////////////////////////////////
														// Build a five-entrant demo after confirming any replacement.
void Menu::demo(int choice) {
    if (choice != 1 && choice != 2) {
        invalidChoice();
    }

    if (event.getParticipantCount() && readLine("Replace this tournament? Type REPLACE: ") != "REPLACE") {
        cout << "Kept current tournament.\n";
        return;
    }

    // [Memory] Move assignment replaces the current event and cleans up its old roster, matches, and nodes.
    event = makeDemo(choice == 1 ? EntryKind::Player : EntryKind::Team);
    hasUnsavedChanges = true;
    cout << "Seeded five entrants (#101-105). Qualifier 1 was a 2-2 draw. Next up:\n";
    showMatch(event, event.getNextMatch());
}

///////////////////////////////////////////////////
														// Load on startup, run the main menu, and save on exit.
int Menu::run() {
    cout << "Esports Tournament & Match Scheduling\n";

    try {
        if (filesystem::exists(primaryFile)) {
            loadPrimary();
        } else {
            cout << "No save found. Starting an empty tournament.\n";
        }
    } catch (const exception& e) {
        canSavePrimary = false;
        fileStatus = string("Load failed: ") + e.what();
        cout << fileStatus << "\nThe original file is protected. Backup export is available.\n";
    }

    try {
        for (;;) {
            const int choice = readMenuChoice(
		"============================================================================================================\n"
		"Thank you for using Esports Tournament Handler\n"
		"This is a demonstration for preforming operations using OOP concepts, data structures, and software engineering practices\n"
		"Thank you to Professor Victor Govidaswamy for his help and direction on this project for Data Structures II\n"
		"==========================================================================================================================\n"
                "==========Main Menu=============",
                {"Register", "Search/View", "Update", "Delete/Cancel", "Matches/Playoffs",
                 "Reports", "Files", "Performance", "Demo/Seed"},
                "Save and Exit");

            if (choice == 0) {
                break;
            }

            const bool teams = event.isTeamEvent();

            switch (choice) {
                case 1:
                    submenu("Register", {"Add Solo Player", "Add Team", "Add Player to Team"},
                            &Menu::registerEntry);
                    break;
                case 2:
                    submenu("Search/View",
                            {teams ? "By Team ID" : "By Participant ID",
                             teams ? "By Team Name" : "By Name",
                             teams ? "All Teams and Rosters" : "All Entrants", "By Match ID"},
                            &Menu::search);
                    break;
                case 3:
                    submenu("Update",
                            {teams ? "Rename Team" : "Rename Participant",
                             teams ? "Change Roster Size" : "Change Role or Roster Size"},
                            &Menu::update);
                    break;
                case 4:
                    submenu("Delete/Cancel", {teams ? "Delete Team" : "Delete Participant", "Cancel Qualifier"},
                            &Menu::remove);
                    break;
                case 5:
                    submenu("Matches/Playoffs",
                            {"Schedule Qualifier", "Score Next Match", "Start Playoffs", "View Next Match"},
                            &Menu::matches);
                    break;
                case 6:
                    submenu("Reports",
                            {"Standings", "Match History", teams ? "Team History" : "Participant History",
                             "Scheduled Matches", "Playoff Bracket", "Preview Qualifier Score"},
                            &Menu::reports);
                    break;
                case 7:
                    submenu("Files", {"Save", "Load/Reload", "Export/Backup", "File Status"}, &Menu::files);
                    break;
                case 8:
                    submenu("Performance", {"Run Benchmarks and Save Timing Log"}, &Menu::performance);
                    break;
                case 9:
                    submenu("Demo/Seed", {"Seed Solo Division", "Seed Team Division"}, &Menu::demo);
                    break;
                default:
                    cout << "Choose a listed menu number.\n";
            }
        }
    } catch (const EndOfInput&) {
        cout << "\nInput closed. Exiting.\n";
    }

    try {
        savePrimary();
    } catch (const exception& e) {
        cerr << "Exit save failed: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
