#ifndef ESPORTS_TOURNAMENT_H
#define ESPORTS_TOURNAMENT_H

#include "BinarySearchTree.h"
#include "LinkedQueue.h"
#include "MatchFormat.h"
#include "OwningPtr.h"
#include "Participants.h"

#include <cstddef>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>

using namespace std;

														// Composition keeps the roster, matches, standings, and schedule in one tournament.
class Tournament {
private:
														    // [Memory] Each map entry owns one record. Erasing the entry destroys that player, team, or match.
    unordered_map<int, OwningPtr<Participant>> participants;
    map<int, OwningPtr<Match>> matches;
    BinarySearchTree<RankingRecord> rankings;						 // [Memory] Owns tree nodes holding ranking values.
    LinkedQueue<int> scheduledMatchIds;							 // [Memory] Queue nodes store IDs. The map owns the matches.
    size_t playoffSize = 0;
    deque<int> survivingSeeds; 								// Remaining entrant IDs in their original seed order.

    void swapWith(Tournament& other) noexcept;
    Participant& editableParticipant(int id);
    void requireAvailablePlayerId(int playerId) const;
    void updateStandings(const Match& match, const Result& result);
    void installRound(const deque<int>& seeds, int round);
    int nextMatchId() const;

public:
    Tournament() = default;
   											 // [Memory] Copies get their own participants, matches, queue nodes, and ranking tree.
    Tournament(const Tournament& other);
    Tournament& operator=(Tournament other) noexcept;
    ~Tournament() = default; 								// [Memory] The maps, ranking tree, and queue release their own records.
 											   // [Memory] Moving transfers the whole event and leaves an empty tournament behind.
    Tournament(Tournament&& other);

    size_t getParticipantCount() const { return participants.size(); }
    size_t getScheduledCount() const { return scheduledMatchIds.size(); }
    size_t getPlayoffSize() const { return playoffSize; }
    bool isTeamEvent() const;
    optional<int> getChampionId() const;
    deque<int> getOpeningByes() const;

    void addParticipant(OwningPtr<Participant> entrantPtr);				 // [Memory] Accepts ownership by value.
    const Participant& getParticipant(int id) const; 					// [Memory] Borrows a map-owned entrant.
    const Team& getTeam(int teamId) const;
    void addTeamMember(int teamId, const Player& player);
    deque<int> findByName(const string& fragment) const;
    void renameParticipant(int id, const string& name);
    void updateDetail(int id, const string& detail);
    void removeParticipant(int id);

											    // The optional ID restores gaps left by canceled qualifiers during file loading.
    int scheduleQualifier(int leftId, int rightId, optional<int> savedId = nullopt);
    void cancelQualifier(int matchId);
    void startPlayoffs(size_t fieldSize);
    void recordNextResult(const Result& result);

  											  // [Memory] Borrowed references expire when the match is removed or the tournament is replaced.
    const Match& getMatch(int id) const;
    const Match& getNextMatch() const { return getMatch(scheduledMatchIds.front()); }
    deque<int> getMatchIds() const;
    deque<int> getSchedule() const { return scheduledMatchIds.getValues(); }
    deque<RankingRecord> previewNextQualifier(const Result& result) const;
    deque<RankingRecord> getStandings() const { return rankings.inOrder(); }
};

#endif // ESPORTS_TOURNAMENT_H
