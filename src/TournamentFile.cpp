#include "TournamentTools.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

using namespace std;

namespace fs = filesystem;

namespace {
///////////////////////////////////////////////////
// Save entrants, qualifiers, and scores in replay order. END marks a complete file.
void writeSnapshot(ostream& out, const Tournament& event) {
    out << "ESPORTS 2\n";

    for (int id : event.findByName("")) {
        const Participant& entrant = event.getParticipant(id);

        if (const auto* teamPtr = dynamic_cast<const Team*>(&entrant)) {
            out << "TEAM " << teamPtr->getTeamId() << ' ' << quoted(teamPtr->getTeamName()) << ' '
                << teamPtr->getRosterSize() << '\n';

            // Each MEMBER line carries its team ID and sits directly under that team.
            for (const Player& player : teamPtr->getMembers()) {
                out << "MEMBER " << teamPtr->getTeamId() << ' ' << player.getId() << ' '
                    << quoted(player.getName()) << ' ' << quoted(player.getRole()) << '\n';
            }
        } else {
            out << "PLAYER " << id << ' ' << quoted(entrant.getName()) << ' '
                << quoted(entrant.getDetail()) << '\n';
        }
    }

    // Keep the original qualifier IDs, including gaps left by cancellations.
    const auto matchIds = event.getMatchIds();

    for (int id : matchIds) {
        const Match& match = event.getMatch(id);

        if (match.getKind() != MatchKind::Qualifier) {
            continue;
        }

        out << "QUALIFIER " << id << ' ' << match.getLeftId() << ' ' << match.getRightId() << '\n';

        if (match.getResult()) {
            out << "SCORE " << id << ' ' << *match.getResult() << '\n';
        }
    }

    if (event.getPlayoffSize()) {
        out << "PLAYOFFS " << event.getPlayoffSize() << '\n';
    }

    for (int id : matchIds) {
        const Match& match = event.getMatch(id);
        // Readers see the matchup here. The loader uses the IDs to replay it.
        out << "# ";
        match.printWithOpponents(out, event.getParticipant(match.getLeftId()).getName(),
                                 event.getParticipant(match.getRightId()).getName()) << '\n';

        if (match.getKind() != MatchKind::Qualifier && match.getResult()) {
            out << "SCORE " << id << ' ' << *match.getResult() << '\n';
        }
    }

    out << "END\n";
}

///////////////////////////////////////////////////
// Rebuild one saved record using the same checks as the console.
void readRecord(const string& kind, istringstream& row, Tournament& event, bool hasRosters) {
    if (kind == "PLAYER" || kind == "TEAM") {
        int participantId;
        string name, detail;

        if (!(row >> participantId >> quoted(name) >> quoted(detail))) {
            throw runtime_error("Expected ID, quoted name and quoted participant detail.");
        }

        // [Memory] The owner releases the new entrant if validation fails.
        if (kind == "PLAYER") {
            event.addParticipant(make_unique<Player>(participantId, name, detail));
        } else {
            auto teamPtr = make_unique<Team>(participantId, name, 1);
            teamPtr->setDetail(detail);
            event.addParticipant(move(teamPtr)); // [Memory] The tournament now owns the team.
        }
    } else if (kind == "MEMBER" && hasRosters) {
        int teamId, playerId;
        string name, role;

        if (!(row >> teamId >> playerId >> quoted(name) >> quoted(role))) {
            throw runtime_error("Expected team ID, player ID, player name, and role.");
        }

        const Team& team = event.getTeam(teamId);

        if (team.getMembers().size() >= static_cast<size_t>(team.getRosterSize())) {
            throw runtime_error("The saved roster contains more players than its team size.");
        }

        event.addTeamMember(teamId, Player(playerId, name, role));
    } else if (kind == "QUALIFIER") {
        int matchId, leftId, rightId;

        if (!(row >> matchId >> leftId >> rightId)) {
            throw runtime_error("Invalid qualifier record.");
        }

        event.scheduleQualifier(leftId, rightId, matchId);
    } else if (kind == "PLAYOFFS") {
        int size;

        if (!(row >> size) || size < 2) {
            throw runtime_error("Invalid playoff size.");
        }

        event.startPlayoffs(static_cast<size_t>(size));
    } else if (kind == "SCORE") {
        int matchId;
        Result score;

        if (!(row >> matchId) || !(row >> score)) {
            throw runtime_error("Expected match ID and score A-B.");
        }

        if (event.getNextMatch().getId() != matchId) {
            throw runtime_error("Score is out of schedule order.");
        }

        event.recordNextResult(score);
    } else {
        throw runtime_error("Unknown record: " + kind);
    }
}

///////////////////////////////////////////////////
// Create a separate staging directory beside the save file.
fs::path stagingDirectory(const fs::path& file) {
    const auto ticks = chrono::steady_clock::now().time_since_epoch().count();

    for (unsigned n = 0; ; ++n) {
        fs::path dir = file;
        dir += ".save-" + to_string(ticks) + "-" + to_string(n);

        if (fs::create_directory(dir)) {
            return dir;
        }
    }
}
}

///////////////////////////////////////////////////
// Finish writing the temporary snapshot before replacing the previous save.
void saveTournament(const Tournament& event, const fs::path& file) {
    if (file.empty()) {
        throw invalid_argument("A save filename is required.");
    }

    const fs::path dir = stagingDirectory(file);
    const fs::path temp = dir / "snapshot";

    try {
        // [Memory] The local stream manages its buffer and closes the file during exception unwinding.
        ofstream out;
        out.exceptions(ios::failbit | ios::badbit);
        out.open(temp);
        writeSnapshot(out, event);
        out.close(); // Detect a failed write before replacing the previous save.
        fs::rename(temp, file);
    } catch (...) {
        error_code ignored;
        fs::remove(temp, ignored);
        fs::remove(dir, ignored);
        throw;
    }

    error_code ignored;
    fs::remove(dir, ignored);
}

///////////////////////////////////////////////////
// Reject a bad header, an invalid record, or a missing END marker.
Tournament loadTournament(const fs::path& file) {
    ifstream input(file);

    if (!input) {
        throw runtime_error("Cannot open " + file.string());
    }

    string line;

    if (!getline(input, line)) {
        throw runtime_error("Empty or unreadable save file.");
    }

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    // Version 1 stored the team size. Version 2 also records individual members.
    const bool hasRosters = line == "ESPORTS 2";

    if (!hasRosters && line != "ESPORTS 1") {
        throw runtime_error("Unsupported save file header.");
    }

    // [Memory] restored owns every record rebuilt so far. If parsing throws, its destructor releases them.
    Tournament restored;
    size_t lineNumber = 1;
    bool ended = false;

    while (getline(input, line)) {
        ++lineNumber;
        istringstream row(line);
        string kind, extra;

        if (!(row >> kind)) {
            continue;
        }

        try {
            if (ended) {
                throw runtime_error("Unexpected content after END.");
            }

            if (hasRosters && kind == "#") {
                continue;
            }

            if (kind == "END") {
                ended = true;
            } else {
                readRecord(kind, row, restored, hasRosters);
            }

            if (row >> extra) {
                throw runtime_error("Unexpected extra field.");
            }
        } catch (const exception& error) {
            throw runtime_error("Save file line " + to_string(lineNumber) + ": " + error.what());
        }
    }

    if (input.bad() || !input.eof() || !ended) {
        throw runtime_error("Incomplete save file; expected END.");
    }

    return restored; // [Memory] The caller receives this tournament by return-value elision or a move.
}
