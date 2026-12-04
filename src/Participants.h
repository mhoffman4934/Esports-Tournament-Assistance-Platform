// Solo players and teams registered in the tournament.
#ifndef ESPORTS_PARTICIPANTS_H
#define ESPORTS_PARTICIPANTS_H

#include "MatchFormat.h"
#include "OwningPtr.h"

#include <deque>
#include <iosfwd>
#include <string>

using namespace std;

enum class EntryKind { Player, Team };

class Participant {
private:
    string displayName;							 // [Memory] The string manages its character storage.
    RankingRecord ranking; 						// [Memory] This value member lives and dies with its participant.

protected:
    Participant(int id, const string& name);

public:
   									 // [Memory] An owning Participant pointer can destroy either a Player or a Team.
    virtual ~Participant() = default;
    int getId() const { return ranking.getParticipantId(); }
  									  // [Memory] These getters lend read-only references to members of this participant.
    const string& getName() const { return displayName; }
    const RankingRecord& getRanking() const { return ranking; }
 									   // Names and rankings go through setters. A participant keeps the same ID.
    void setName(const string& name);
    void setRanking(const RankingRecord& newRanking);

   									 // Players and teams supply their own details and copy their own concrete type.
    virtual OwningPtr<Participant> clone() const = 0;
    virtual EntryKind getKind() const = 0;
    virtual string getDetail() const = 0;
    virtual void setDetail(const string& detail) = 0;
    friend ostream& operator<<(ostream& out, const Participant& entrant);
};

class Player final : public Participant {
private:
    string role;							 // [Memory] Player owns the role text. getRole() borrows this string.

public:
    Player(int id, const string& name, const string& playerRole);
    Player(const Player&) = default;
    Player(Player&&) = default;
    Player& operator=(const Player&) = default;
    Player& operator=(Player&&) = default;
    virtual ~Player() override = default;

    virtual OwningPtr<Participant> clone() const override;
    virtual EntryKind getKind() const override { return EntryKind::Player; }
    const string& getRole() const { return role; }
    void setRole(const string& newRole);
    virtual string getDetail() const override { return role; }
    virtual void setDetail(const string& newRole) override { setRole(newRole); }
};

class Team final : public Participant {
private:
    int rosterSize = 1;
    deque<Player> members;						 // [Memory] The team owns its players in registration order.

public:
    Team(int teamId, const string& teamName, int startingSize);
    Team(const Team&) = default;
    Team(Team&&) = default;
    Team& operator=(const Team&) = default;
    Team& operator=(Team&&) = default;
    virtual ~Team() override = default;

    virtual OwningPtr<Participant> clone() const override;
    virtual EntryKind getKind() const override { return EntryKind::Team; }
    int getTeamId() const { return getId(); }
    const string& getTeamName() const { return getName(); }
    int getRosterSize() const { return rosterSize; }
    const deque<Player>& getMembers() const { return members; }
    bool hasMember(int playerId) const;
    void addMember(const Player& player);
    void setRosterSize(int newSize);
    virtual string getDetail() const override;
    virtual void setDetail(const string& size) override;
};

#endif // ESPORTS_PARTICIPANTS_H
