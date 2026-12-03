#ifndef ESPORTS_TOURNAMENT_H
#define ESPORTS_TOURNAMENT_H

#include "Domain.h"
#include "Structures.h"
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

// Composition keeps the roster, matches, standings, and schedule in one tournament.
class Tournament {

private:

    // [Memory] Each map entry owns one record. Erasing the entry destroys that player, team, or match.
    unordered_map<int, unique_ptr<Participant>> participants_;
    map<int, unique_ptr<Match>> matches_;
    BinarySearchTree<RankingRecord> rankings_; // [Memory] Owns tree nodes holding ranking values.
    LinkedQueue<int> scheduled_; // [Memory] Owns queue nodes holding IDs. The match objects belong to matches_.
    size_t playoffSize_ = 0;
    vector<int> survivingSeeds_; // [Memory] Owns the buffer of remaining IDs in original seed order.

    void swapWith(Tournament& other) noexcept;
    Participant& editableParticipant(int id);
    void requireAvailablePlayerId(int playerId) const;
    void updateStandings(const Match& match, const Result& result);
    void installRound(const vector<int>& seeds, int round);
    int nextMatchId() const;

public:

    Tournament() = default;
    // [Memory] Copies get their own participants, matches, queue nodes, and ranking tree.
    Tournament(const Tournament& other);
    Tournament& operator=(Tournament other) noexcept;
    ~Tournament() = default; // [Memory] The maps, ranking tree, and queue release their own records.
    // [Memory] Moving transfers the whole event and leaves an empty tournament behind.
    Tournament(Tournament&& other) noexcept;

    size_t getParticipantCount() const { return participants_.size(); }
    size_t getScheduledCount() const { return scheduled_.size(); }
    size_t getPlayoffSize() const { return playoffSize_; }
    bool isTeamEvent() const;
    optional<int> getChampionId() const;
    vector<int> getOpeningByes() const;

    void addParticipant(unique_ptr<Participant> entrant); // [Memory] Accepts ownership by value.
    const Participant& getParticipant(int id) const; // [Memory] Borrows a map-owned entrant.
    const Team& getTeam(int teamId) const;
    void addTeamMember(int teamId, const Player& player);
    vector<int> findByName(const string& fragment) const;
    void renameParticipant(int id, const string& name);
    void updateDetail(int id, const string& detail);
    void removeParticipant(int id);

    // The optional ID restores gaps left by canceled qualifiers during file loading.
    int scheduleQualifier(int leftId, int rightId, optional<int> savedId = nullopt);
    void cancelQualifier(int matchId);
    void startPlayoffs(size_t fieldSize);
    void recordNextResult(const Result& result);

    // [Memory] A borrowed match reference expires when that match is destroyed, including on tournament replacement.
    const Match& getMatch(int id) const;
    const Match& getNextMatch() const { return getMatch(scheduled_.front()); }
    vector<int> getMatchIds() const;
    vector<int> getSchedule() const;
    vector<RankingRecord> previewNextQualifier(const Result& result) const;
    vector<RankingRecord> getStandings() const { return rankings_.inOrder(); }
};

#endif // ESPORTS_TOURNAMENT_H
