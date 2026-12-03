#include "Domain.h"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>

using namespace std;

// ---------------------------
// Trim outside spaces and reject blank or multiline names and roles.
string checkedText(const string& text) {
    const auto first = text.find_first_not_of(' ');
    if (first == string::npos ||
        any_of(text.begin(), text.end(), [](unsigned char c) { return iscntrl(c); }))
        throw invalid_argument("Enter text on one line with at least one visible character.");
    return text.substr(first, text.find_last_not_of(' ') - first + 1);
}

// ---------------------------
// [Memory] Return a stage label backed by a string literal.
const char* stageName(MatchKind kind) {
    switch (kind) {
        case MatchKind::Qualifier: return "Qualifier";
        case MatchKind::Elimination: return "Elimination";
        case MatchKind::Final: return "Final";
    }
    throw logic_error("Unknown match type.");
}
}

// ---------------------------
// Validate both supplied scores through the same setter used for input.
Result::Result(int left, int right) { setScores(left, right); }

// ---------------------------
// Check both scores before changing either one.
void Result::setScores(int left, int right) {
    if (left < 0 || right < 0) throw invalid_argument("Scores cannot be negative.");
    left_ = left;
    right_ = right;
}

// ---------------------------
// Parse one A-B score. A malformed line leaves the previous score intact.
istream& operator>>(istream& in, Result& result) {
    string line;
    if (!getline(in, line)) return in;
    istringstream fields(line);
    int left, right;
    char separator, extra;
    if (!(fields >> left >> separator >> right) || separator != '-' || left < 0 ||
        right < 0 || (fields >> extra)) {
        in.setstate(ios::failbit);
    } else {
        result.setScores(left, right);
    }
    return in;
}

// ---------------------------
// Write the score as A-B using its read-only getters.
ostream& operator<<(ostream& out, const Result& result) {
    return out << result.getLeft() << '-' << result.getRight();
}

// ---------------------------
// Start the entrant at zero points under a positive ID.
RankingRecord::RankingRecord(int participantId) : participantId_(participantId) {
    if (participantId <= 0) throw invalid_argument("Participant ID must be positive.");
}

// ---------------------------
// Return updated totals so the old ranking key can still be removed.
RankingRecord RankingRecord::afterGame(int scored, int conceded) const {
    if (scored < 0 || conceded < 0) throw invalid_argument("Scores cannot be negative.");
    RankingRecord updated(*this); // [Memory] The ordinary copy constructor copies this record's numeric fields.
    if (scored > conceded) ++updated.wins_;
    else if (scored < conceded) ++updated.losses_;
    else ++updated.draws_;
    updated.difference_ += static_cast<int64_t>(scored) - conceded;
    return updated;
}

// ---------------------------
// Higher points rank first, then higher score difference, then the lower ID.
bool RankingRecord::operator<(const RankingRecord& other) const {
    if (getPoints() != other.getPoints()) return getPoints() > other.getPoints();
    if (difference_ != other.difference_) return difference_ > other.difference_;
    return participantId_ < other.participantId_;
}

// ---------------------------
// Give each entrant a ranking record and a validated display name.
Participant::Participant(int id, const string& name) : ranking_(id) { setName(name); }

// ---------------------------
// Use the same name rules for registration and later edits.
void Participant::setName(const string& name) { name_ = checkedText(name); }

// ---------------------------
// Only accept a ranking that belongs to this participant.
void Participant::setRanking(const RankingRecord& ranking) {
    if (ranking.getParticipantId() != getId())
        throw invalid_argument("A ranking belongs to one participant.");
    ranking_ = ranking;
}

// ---------------------------
// Team records list their players. Solo records show the entrant's role.
ostream& operator<<(ostream& out, const Participant& entrant) {
    if (const auto* team = dynamic_cast<const Team*>(&entrant)) {
        out << "Team ID: " << team->getTeamId() << " | Team Name: " << team->getTeamName()
            << "\nRoster: " << team->getMembers().size() << " of " << team->getRosterSize()
            << " players named";
        for (const Player& player : team->getMembers())
            out << "\n  Player ID: " << player.getId() << " | Name: " << player.getName()
                << " | Role: " << player.getRole();
        return out;
    }
    return out << '#' << entrant.getId() << ' ' << entrant.getName() << " (Player, role: "
               << entrant.getDetail() << ')';
}

// ---------------------------
// Register a solo entrant with a name and a role.
Player::Player(int id, const string& name, const string& role)
    : Participant(id, name) { setRole(role); }

// ---------------------------
// [Memory] Copy this player, including the role and qualifier totals.
unique_ptr<Participant> Player::clone() const { return make_unique<Player>(*this); }

// ---------------------------
// Reject an empty role even when the edit comes through the base class.
void Player::setRole(const string& role) { role_ = checkedText(role); }

// ---------------------------
// Validate the roster size when registering a team.
Team::Team(int teamId, const string& teamName, int rosterSize)
    : Participant(teamId, teamName) { setRosterSize(rosterSize); }

// ---------------------------
// [Memory] The team copy gets its own player vector and qualifier totals.
unique_ptr<Participant> Team::clone() const { return make_unique<Team>(*this); }

// ---------------------------
// A player ID identifies one member within the roster.
bool Team::hasMember(int playerId) const {
    return any_of(members_.begin(), members_.end(),
                  [playerId](const Player& player) { return player.getId() == playerId; });
}

// ---------------------------
// Fill an unnamed spot first. Adding to a full roster increases its size.
void Team::addMember(const Player& player) {
    if (hasMember(player.getId())) throw invalid_argument("This player ID is already on the team.");
    members_.push_back(player); // [Memory] Store an independent copy owned by this team.
    if (members_.size() > static_cast<size_t>(rosterSize_)) ++rosterSize_;
}

// ---------------------------
// Keep enough places for everyone already named on the roster.
void Team::setRosterSize(int rosterSize) {
    if (rosterSize < 1) throw invalid_argument("A team needs at least one member.");
    if (static_cast<size_t>(rosterSize) < members_.size())
        throw invalid_argument("Roster size cannot be smaller than the number of named players.");
    rosterSize_ = rosterSize;
}

// ---------------------------
// Expose the roster size as text for reports and save files.
string Team::getDetail() const { return to_string(rosterSize_); }

// ---------------------------
// Parse the entire field before updating the roster size.
void Team::setDetail(const string& size) {
    istringstream fields(size);
    int count;
    char extra;
    if (!(fields >> count) || (fields >> extra))
        throw invalid_argument("Roster size must be a whole number.");
    setRosterSize(count);
}

// ---------------------------
// Require a positive match ID and two different participant IDs.
Match::Match(int id, int leftId, int rightId, int round)
    : id_(id), leftId_(leftId), rightId_(rightId), round_(round) {
    if (id <= 0 || leftId <= 0 || rightId <= 0 || leftId == rightId)
        throw invalid_argument("A match needs a positive ID and two different entrants.");
}

// ---------------------------
// [Memory] Copy the qualifier with its score and draw rule.
unique_ptr<Match> Qualifier::clone() const { return make_unique<Qualifier>(*this); }

// ---------------------------
// Elimination rounds start at one.
Elimination::Elimination(int id, int left, int right, int round) : Match(id, left, right, round) {
    if (round < 1) throw invalid_argument("Playoff rounds start at 1.");
}

// ---------------------------
// [Memory] Copy this elimination match with its round and result.
unique_ptr<Match> Elimination::clone() const { return make_unique<Elimination>(*this); }

// ---------------------------
// A final must belong to a playoff round.
Final::Final(int id, int left, int right, int round) : Match(id, left, right, round) {
    if (round < 1) throw invalid_argument("Playoff rounds start at 1.");
}

// ---------------------------
// [Memory] Preserve the final's match type when copying a bracket.
unique_ptr<Match> Final::clone() const { return make_unique<Final>(*this); }

// ---------------------------
// Ask the concrete match whether it allows a draw. A result can be entered once.
void Match::validateResult(const Result& result) const {
    if (result_) throw logic_error("This match already has a result.");
    if (!allowsDraw() && result.isDraw())
        throw invalid_argument("A playoff match needs a winner. Enter the tiebreak score.");
}

// ---------------------------
// Store the score only after the match rules accept it.
void Match::setResult(const Result& result) {
    validateResult(result);
    result_ = result; // [Memory] Copy the score by value into this match's optional storage.
}

// ---------------------------
// Show the two opponents on one line with the stage and score.
ostream& Match::printWithOpponents(ostream& out, const string& left, const string& right) const {
    out << "Match " << getId() << " [" << stageName(getKind());
    if (getRound()) out << ", round " << getRound();
    out << "] " << left << " vs " << right;
    const auto& score = getResult();
    if (score) return out << " | " << *score;
    return out << " | scheduled";
}

// ---------------------------
// A standalone match can identify its opponents by ID without a tournament lookup.
ostream& operator<<(ostream& out, const Match& match) {
    return match.printWithOpponents(out, "#" + to_string(match.getLeftId()), "#" + to_string(match.getRightId()));
}
