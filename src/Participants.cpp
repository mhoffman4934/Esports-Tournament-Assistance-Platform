#include "Participants.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <ostream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

///////////////////////////////////////////////////
// Trim outside spaces and reject blank or multiline names and roles.
string checkedText(const string& text) {
    const auto first = text.find_first_not_of(' ');

    if (first == string::npos ||
        any_of(text.begin(), text.end(), [](unsigned char c) { return iscntrl(c); })) {
        throw invalid_argument("Enter text on one line with at least one visible character.");
    }

    return text.substr(first, text.find_last_not_of(' ') - first + 1);
}

} // namespace

///////////////////////////////////////////////////
// Give each entrant a ranking record and a validated display name.
Participant::Participant(int id, const string& name) : ranking(id) { setName(name); }

///////////////////////////////////////////////////
// Use the same name rules for registration and later edits.
void Participant::setName(const string& name) { displayName = checkedText(name); }

///////////////////////////////////////////////////
// Only accept a ranking that belongs to this participant.
void Participant::setRanking(const RankingRecord& newRanking) {
    if (newRanking.getParticipantId() != getId()) {
        throw invalid_argument("A ranking belongs to one participant.");
    }

    ranking = newRanking;
}

///////////////////////////////////////////////////
// Team records list their players. Solo records show the entrant's role.
ostream& operator<<(ostream& out, const Participant& entrant) {
    if (const auto* teamPtr = dynamic_cast<const Team*>(&entrant)) {
        out << "Team ID: " << teamPtr->getTeamId() << " | Team Name: " << teamPtr->getTeamName()
            << "\nRoster: " << teamPtr->getMembers().size() << " of " << teamPtr->getRosterSize()
            << " players named";

        for (const Player& player : teamPtr->getMembers()) {
            out << "\n  Player ID: " << player.getId() << " | Name: " << player.getName()
                << " | Role: " << player.getRole();
        }

        return out;
    }

    return out << '#' << entrant.getId() << ' ' << entrant.getName() << " (Player, role: "
               << entrant.getDetail() << ')';
}

///////////////////////////////////////////////////
// Register a solo entrant with a name and a role.
Player::Player(int id, const string& name, const string& playerRole)
    : Participant(id, name) { setRole(playerRole); }

///////////////////////////////////////////////////
// [Memory] Copy this player, including the role and qualifier totals.
OwningPtr<Participant> Player::clone() const { return make_unique<Player>(*this); }

///////////////////////////////////////////////////
// Reject an empty role even when the edit comes through the base class.
void Player::setRole(const string& newRole) { role = checkedText(newRole); }

///////////////////////////////////////////////////
// Validate the roster size when registering a team.
Team::Team(int teamId, const string& teamName, int startingSize)
    : Participant(teamId, teamName) { setRosterSize(startingSize); }

///////////////////////////////////////////////////
// [Memory] The team copy gets its own roster and qualifier totals.
OwningPtr<Participant> Team::clone() const { return make_unique<Team>(*this); }

///////////////////////////////////////////////////
// A player ID identifies one member within the roster.
bool Team::hasMember(int playerId) const {
    return any_of(members.begin(), members.end(),
                  [playerId](const Player& player) { return player.getId() == playerId; });
}

///////////////////////////////////////////////////
// Fill an unnamed spot first. Adding to a full roster increases its size.
void Team::addMember(const Player& player) {
    if (hasMember(player.getId())) {
        throw invalid_argument("This player ID is already on the team.");
    }

    members.push_back(player); // [Memory] Store an independent copy owned by this team.

    if (members.size() > static_cast<size_t>(rosterSize)) {
        ++rosterSize;
    }
}

///////////////////////////////////////////////////
// Keep enough places for everyone already named on the roster.
void Team::setRosterSize(int newSize) {
    if (newSize < 1) {
        throw invalid_argument("A team needs at least one member.");
    }

    if (static_cast<size_t>(newSize) < members.size()) {
        throw invalid_argument("Roster size cannot be smaller than the number of named players.");
    }

    rosterSize = newSize;
}

///////////////////////////////////////////////////
// Expose the roster size as text for reports and save files.
string Team::getDetail() const { return to_string(rosterSize); }

///////////////////////////////////////////////////
// Parse the entire field before updating the roster size.
void Team::setDetail(const string& size) {
    istringstream fields(size);
    int count;
    char extra;

    if (!(fields >> count) || (fields >> extra)) {
        throw invalid_argument("Roster size must be a whole number.");
    }

    setRosterSize(count);
}
