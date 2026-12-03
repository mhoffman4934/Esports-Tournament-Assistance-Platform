//Tournement Implementation File
//Holds implementation and functionality for when the a tournment is made
//Defines tournment operation
//12/3/2026

#include "Tournament.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <utility>

using namespace std;

namespace {
// ---------------------------
// Lowercase a copy so a search leaves the original display name intact.
string lowerCase(string text) {
    transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return text;
}

// ---------------------------
// Count how many top seeds skip the opening round.
size_t byeCount(size_t count) {
    size_t capacity = 2;
    while (capacity < count) capacity *= 2;
    return capacity - count;
}
}

// ---------------------------
// [Memory] Clone the roster and matches, and copy the queue, rankings, and seeds.
Tournament::Tournament(const Tournament& other)
    : rankings_(other.rankings_), scheduled_(other.scheduled_), playoffSize_(other.playoffSize_),
      survivingSeeds_(other.survivingSeeds_) {
    participants_.reserve(other.participants_.size());
    for (const auto& [id, entrant] : other.participants_)
        participants_.emplace(id, entrant->clone());
    for (const auto& [id, match] : other.matches_)
        matches_.emplace(id, match->clone());
}

// ---------------------------
// [Memory] Swap the records and playoff state together so the bracket matches its roster.
void Tournament::swapWith(Tournament& other) noexcept {
    participants_.swap(other.participants_);
    matches_.swap(other.matches_);
    swap(rankings_, other.rankings_);
    swap(scheduled_, other.scheduled_);
    swap(playoffSize_, other.playoffSize_);
    survivingSeeds_.swap(other.survivingSeeds_);
}

// ---------------------------
// [Memory] Take the existing records and leave the source ready for a new event.
Tournament::Tournament(Tournament&& other) noexcept {
    swapWith(other);
}

// ---------------------------
// [Memory] Swap in the copied or moved event. The argument releases the old records.
Tournament& Tournament::operator=(Tournament other) noexcept {
    swapWith(other);
    return *this;
}

// ---------------------------
// The first entrant sets the division for this tournament.
bool Tournament::isTeamEvent() const {
    return !participants_.empty() && participants_.begin()->second->getKind() == EntryKind::Team;
}

// ---------------------------
// Return a read-only entrant for a report, search, or save.
const Participant& Tournament::getParticipant(int id) const {
    auto it = participants_.find(id);
    if (it == participants_.end())
        throw out_of_range(isTeamEvent() ? "No team has that Team ID." : "No participant has that ID.");
    return *it->second;
}

// ---------------------------
// Only roster edits and scoring need a writable participant.
Participant& Tournament::editableParticipant(int id) {
    auto it = participants_.find(id);
    if (it == participants_.end())
        throw out_of_range(isTeamEvent() ? "No team has that Team ID." : "No participant has that ID.");
    return *it->second;
}

// ---------------------------
// Look up the team before reading or displaying its members.
const Team& Tournament::getTeam(int teamId) const {
    const auto* team = dynamic_cast<const Team*>(&getParticipant(teamId));
    if (!team) throw invalid_argument("That ID belongs to a solo player.");
    return *team;
}

// ---------------------------
// A player can occupy one team's roster in this tournament.
void Tournament::requireAvailablePlayerId(int playerId) const {
    for (const auto& entry : participants_) {
        const auto* team = dynamic_cast<const Team*>(entry.second.get());
        if (team && team->hasMember(playerId))
            throw invalid_argument("Player ID " + to_string(playerId) + " is already on " + team->getTeamName() + ".");
    }
}

// ---------------------------
// Add the player to the team. Only the team enters the standings and match queue.
void Tournament::addTeamMember(int teamId, const Player& player) {
    auto* team = dynamic_cast<Team*>(&editableParticipant(teamId));
    if (!team) throw invalid_argument("That ID belongs to a solo player.");
    requireAvailablePlayerId(player.getId());
    team->addMember(player);
}

// ---------------------------
// Reject a duplicate ID or a mixed division before adding a ranking.
void Tournament::addParticipant(unique_ptr<Participant> entrant) {
    if (!entrant) throw invalid_argument("A participant is required.");
    if (playoffSize_) throw logic_error("Registration closed when playoffs began.");
    if (!participants_.empty() && participants_.begin()->second->getKind() != entrant->getKind())
        throw invalid_argument(isTeamEvent() ? "Use Add Player to Team to enter a member in this team tournament."
                                             : "This tournament is registered for solo players.");
    const int id = entrant->getId();
    if (participants_.count(id))
        throw invalid_argument(entrant->getKind() == EntryKind::Team
                               ? "Duplicate Team ID." : "Duplicate participant ID.");
    if (const auto* team = dynamic_cast<const Team*>(entrant.get())) {
        for (const Player& player : team->getMembers()) requireAvailablePlayerId(player.getId());
    }
    // Newly registered entrants start with a clean record.
    entrant->setRanking(RankingRecord(id));
    // [Memory] Move the validated entrant into the roster. The map now owns it.
    participants_.emplace(id, move(entrant));
    try {
        rankings_.insert(getParticipant(id).getRanking());
    } catch (...) {
        participants_.erase(id); // [Memory] Roll back registration and release the entrant if BST insertion fails.
        throw;
    }
}

// ---------------------------
// Match part of a name regardless of case and return IDs in order.
vector<int> Tournament::findByName(const string& fragment) const {
    const string needle = lowerCase(fragment);
    vector<int> ids;
    for (const auto& [id, entrant] : participants_)
        if (lowerCase(entrant->getName()).find(needle) != string::npos)
            ids.push_back(id);
    sort(ids.begin(), ids.end());
    return ids;
}

// ---------------------------
// Change the display name while keeping its ID and match history.
void Tournament::renameParticipant(int id, const string& name) {
    editableParticipant(id).setName(name);
}

// ---------------------------
// Let the concrete player or team validate its own detail.
void Tournament::updateDetail(int id, const string& detail) {
    editableParticipant(id).setDetail(detail);
}

// ---------------------------
// Keep entrants referenced by matches so history stays readable.
void Tournament::removeParticipant(int id) {
    const RankingRecord old = getParticipant(id).getRanking(); // [Memory] This value copy survives participant removal.
    if (playoffSize_) throw logic_error("The playoff roster is locked.");
    for (const auto& entry : matches_) {
        if (entry.second->involves(id))
            throw logic_error("Participant has a match. Cancel pending qualifiers first; completed history is retained.");
    }
    // [Memory] First remove a ranking node, then destroy the participant through its map-owned unique_ptr.
    rankings_.erase(old);
    participants_.erase(id);
}

// ---------------------------
// Give callers read-only access to a match by ID.
const Match& Tournament::getMatch(int id) const {
    auto it = matches_.find(id);
    if (it == matches_.end()) throw out_of_range("No match has that ID.");
    return *it->second;
}

// ---------------------------
// Return match IDs in creation order for history and persistence.
vector<int> Tournament::getMatchIds() const {
    vector<int> ids;
    ids.reserve(matches_.size()); // [Memory] Reserve capacity for the IDs before appending them.
    for (const auto& item : matches_) ids.push_back(item.first);
    return ids;
}

// ---------------------------
// [Memory] Drain a deep copy to report the schedule without consuming live matches.
vector<int> Tournament::getSchedule() const {
    LinkedQueue<int> snapshot(scheduled_);
    vector<int> ids;
    ids.reserve(snapshot.size()); // [Memory] The returned vector owns its own ID buffer.
    while (!snapshot.empty()) {
        ids.push_back(snapshot.front());
        snapshot.pop();
    }
    return ids;
}

// ---------------------------
// Choose the next ID above all current matches and check for overflow.
int Tournament::nextMatchId() const {
    if (matches_.empty()) return 1;
    const int last = matches_.rbegin()->first;
    if (last == numeric_limits<int>::max()) throw overflow_error("No match IDs remain.");
    return last + 1;
}

// ---------------------------
// Add the qualifier to the match index and the end of the FIFO queue.
int Tournament::scheduleQualifier(int leftId, int rightId, optional<int> savedId) {
    if (playoffSize_) throw logic_error("Qualifiers close when playoffs begin.");
    getParticipant(leftId);
    getParticipant(rightId);
    const int next = nextMatchId();
    const int id = savedId.value_or(next);
    if (id < next) throw invalid_argument("Match IDs must increase and be unique.");
    // [Memory] Allocate the qualifier under a local owner, then move that owner into matches_.
    auto match = make_unique<Qualifier>(id, leftId, rightId);
    matches_.emplace(id, move(match));
    try {
        scheduled_.enqueue(id);
    } catch (...) {
        matches_.erase(id); // [Memory] If the queue cannot add its node, the map releases the new match.
        throw;
    }
    return id;
}

// ---------------------------
// Remove an unplayed qualifier from both the queue and the match index.
void Tournament::cancelQualifier(int matchId) {
    const Match& match = getMatch(matchId);
    if (match.getKind() != MatchKind::Qualifier || match.getResult())
        throw logic_error("Only an unplayed qualifier can be canceled.");
    // [Memory] Unlink and free the ID's queue node, then release the separate match object.
    scheduled_.erase(matchId);
    matches_.erase(matchId);
}

namespace {
// ---------------------------
// Replace both BST keys after a qualifier changes the rankings.
pair<RankingRecord, RankingRecord> applyScoreToIndex(BinarySearchTree<RankingRecord>& index,
        const RankingRecord& left, const RankingRecord& right, const Result& result) {
    const auto newLeft = left.afterGame(result.getLeft(), result.getRight());
    const auto newRight = right.afterGame(result.getRight(), result.getLeft());

    // [Memory] Add both new ranking nodes before erasing the old ones. Roll back if the second insert fails.
    index.insert(newLeft);
    try {
        index.insert(newRight);
    } catch (...) {
        index.erase(newLeft);
        throw;
    }
    index.erase(left);
    index.erase(right);
    return {newLeft, newRight};
}
}

// ---------------------------
// [Memory] Borrow the two entrants being scored and install their new rankings.
void Tournament::updateStandings(const Match& match, const Result& result) {
    Participant& left = editableParticipant(match.getLeftId());
    Participant& right = editableParticipant(match.getRightId());
    const auto updated = applyScoreToIndex(rankings_, left.getRanking(), right.getRanking(), result);
    left.setRanking(updated.first);
    right.setRanking(updated.second);
}

// ---------------------------
// Try a qualifier score on a copy of the ranking tree.
vector<RankingRecord> Tournament::previewNextQualifier(const Result& result) const {
    const Match& match = getNextMatch();
    if (match.getKind() != MatchKind::Qualifier)
        throw logic_error("Only qualifier scores affect the standings.");
    // [Memory] The preview owns a deep copy. The returned standings own their values after preview is destroyed.
    BinarySearchTree<RankingRecord> preview(rankings_);
    applyScoreToIndex(preview, getParticipant(match.getLeftId()).getRanking(),
                     getParticipant(match.getRightId()).getRanking(), result);
    return preview.inOrder();
}

// ---------------------------
// Give byes to the highest seeds and pair the remaining seeds from opposite ends.
void Tournament::installRound(const vector<int>& seeds, int round) {
    const size_t count = seeds.size();
    const size_t byes = byeCount(count);
    const size_t games = (count - byes) / 2;

    // [Memory] These local owners release a partially built round if any allocation throws.
    map<int, unique_ptr<Match>> newMatches;
    LinkedQueue<int> newSchedule;
    int64_t next = nextMatchId();
    for (size_t i = 0; i < games; ++i, ++next) {
        if (next > numeric_limits<int>::max()) throw overflow_error("No match IDs remain.");
        const int id = static_cast<int>(next);
        const int left = seeds[byes + i], right = seeds[count - 1 - i];
        // [Memory] Each make_unique allocates the concrete match and gives its map slot exclusive ownership.
        if (count == 2) newMatches[id] = make_unique<Final>(id, left, right, round);
        else newMatches[id] = make_unique<Elimination>(id, left, right, round);
        newSchedule.enqueue(id);
    }
    // [Memory] Transfer the new matches and replace the old queue with the next round.
    matches_.merge(newMatches);
    scheduled_ = move(newSchedule);
}

// ---------------------------
// Take the top qualifiers and lock the roster for the playoff rounds.
void Tournament::startPlayoffs(size_t fieldSize) {
    if (playoffSize_) throw logic_error("Playoffs already started.");
    if (!scheduled_.empty()) throw logic_error("Finish or cancel every scheduled qualifier first.");
    if (fieldSize < 2 || fieldSize > participants_.size())
        throw invalid_argument("The playoff field must be between 2 and the registered count.");
    vector<int> seeds;
    const auto standings = getStandings();
    for (size_t i = 0; i < fieldSize; ++i)
        seeds.push_back(standings[i].getParticipantId());
    installRound(seeds, 1);
    survivingSeeds_ = move(seeds); // [Memory] Move the vector's ID buffer into the tournament.
    playoffSize_ = fieldSize;
}

// ---------------------------
// [Memory] Score the next match. The map keeps its history after the queue drops its ID.
void Tournament::recordNextResult(const Result& result) {
    Match& match = *matches_.at(scheduled_.front());
    match.validateResult(result); // A rejected tie leaves the queue and bracket untouched.
    if (match.getKind() == MatchKind::Qualifier) {
        updateStandings(match, result);
        scheduled_.pop();
    } else {
        const int loser = result.getLeft() > result.getRight() ? match.getRightId() : match.getLeftId();
        auto survivors = survivingSeeds_; // [Memory] Work on a separate vector with its own buffer.
        const auto eliminated = find(survivors.begin(), survivors.end(), loser);
        if (eliminated == survivors.end()) throw logic_error("Match refers to an inactive seed.");
        survivors.erase(eliminated);
        if (scheduled_.size() == 1 && survivors.size() > 1)
            installRound(survivors, match.getRound() + 1);
        else
            scheduled_.pop();
        survivingSeeds_.swap(survivors); // [Memory] The local vector takes the old buffer and releases it on scope exit.
    }
    match.setResult(result);
}

// ---------------------------
// Read the opening byes from the frozen qualifier standings.
vector<int> Tournament::getOpeningByes() const {
    vector<int> ids;
    if (!playoffSize_) return ids;
    const auto byes = byeCount(playoffSize_);
    if (byes > 0) {
        const auto seeds = getStandings(); // Qualifier standings freeze when playoffs start.
        for (size_t i = 0; i < byes; ++i) ids.push_back(seeds[i].getParticipantId());
    }
    return ids;
}

// ---------------------------
// A single surviving playoff seed is the champion.
optional<int> Tournament::getChampionId() const {
    if (survivingSeeds_.size() == 1) return survivingSeeds_.front();
    return nullopt;
}
