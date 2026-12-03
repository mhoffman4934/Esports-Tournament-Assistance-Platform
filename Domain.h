//Result Storage, Record Persistance through ID, and Participant Information
//12/3/2024
#ifndef ESPORTS_DOMAIN_H
#define ESPORTS_DOMAIN_H

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;

// A match score is entered and displayed in left-right order, for example 3-1.
class Result {

private:

    // [Memory] A Result stores both scores directly inside the object.
    int left_ = 0;
    int right_ = 0;

public:

    Result() = default; // Start at 0-0 until a score is entered.
    Result(int left, int right);
    int getLeft() const { return left_; }
    int getRight() const { return right_; }
    bool isDraw() const { return left_ == right_; }
    void setScores(int left, int right);
    // [Memory] The friend operators borrow their arguments. Only input changes the score.
    friend istream& operator>>(istream& in, Result& result);
    friend ostream& operator<<(ostream& out, const Result& result);
};

// A record keeps the same ID as its totals change after each qualifier.
class RankingRecord {

private:

    int participantId_;
    int64_t wins_ = 0, draws_ = 0, losses_ = 0, difference_ = 0;

public:

    explicit RankingRecord(int participantId);
    int getParticipantId() const { return participantId_; }
    int64_t getWins() const { return wins_; }
    int64_t getDraws() const { return draws_; }
    int64_t getLosses() const { return losses_; }
    int64_t getDifference() const { return difference_; }
    int64_t getPoints() const { return 3 * wins_ + draws_; }
    RankingRecord afterGame(int scored, int conceded) const;
    bool operator<(const RankingRecord& other) const;
};

enum class EntryKind { Player, Team };

class Participant {

private:

    string name_; // [Memory] The string manages its character storage.
    RankingRecord ranking_; // [Memory] This value member lives and dies with its participant.

protected:

    Participant(int id, const string& name);

public:

    // [Memory] Destroying a Player or Team through a Participant destructor.
    virtual ~Participant() = default;
    int getId() const { return ranking_.getParticipantId(); }
    // [Memory] These getters lend read-only references to members of this participant.
    const string& getName() const { return name_; }
    const RankingRecord& getRanking() const { return ranking_; }
    // Names and rankings go through setters. A participant keeps the same ID.
    void setName(const string& name);
    void setRanking(const RankingRecord& ranking);

    // Players and teams supply their own details and copy their own concrete type.
    virtual unique_ptr<Participant> clone() const = 0;
    virtual EntryKind getKind() const = 0;
    virtual string getDetail() const = 0;
    virtual void setDetail(const string& detail) = 0;
    friend ostream& operator<<(ostream& out, const Participant& entrant);
};

class Player final : public Participant {

private:

    string role_; // [Memory] Player owns the role text. getRole() borrows this string.

public:

    Player(int id, const string& name, const string& role);
    unique_ptr<Participant> clone() const override;
    EntryKind getKind() const override { return EntryKind::Player; }
    const string& getRole() const { return role_; }
    void setRole(const string& role);
    string getDetail() const override { return role_; }
    void setDetail(const string& role) override { setRole(role); }
};

class Team final : public Participant {
private:

    int rosterSize_ = 1;
    vector<Player> members_; // [Memory] Each team owns its players by value including their names and roles.

public:

    Team(int teamId, const string& teamName, int rosterSize);
    unique_ptr<Participant> clone() const override;
    EntryKind getKind() const override { return EntryKind::Team; }
    int getTeamId() const { return getId(); }
    const string& getTeamName() const { return getName(); }
    int getRosterSize() const { return rosterSize_; }
    const vector<Player>& getMembers() const { return members_; }
    bool hasMember(int playerId) const;
    void addMember(const Player& player);
    void setRosterSize(int rosterSize);
    string getDetail() const override;
    void setDetail(const string& size) override;
};

enum class MatchKind { Qualifier, Elimination, Final };

class Match {

private:

    // [Memory] A match stores participant IDs by value. The roster owns the actual participants.
    int id_, leftId_, rightId_, round_;
    optional<Result> result_; // [Memory] An engaged optional holds its Result inside the Match object.

protected:

    Match(int id, int leftId, int rightId, int round);

public:

    // [Memory] The match map can destroy a Qualifier, Elimination, or Final through a Match pointer.
    virtual ~Match() = default;
    int getId() const { return id_; }
    int getLeftId() const { return leftId_; }
    int getRightId() const { return rightId_; }
    int getRound() const { return round_; }
    const optional<Result>& getResult() const { return result_; } // [Memory] Borrows this match's result slot.
    bool involves(int id) const { return leftId_ == id || rightId_ == id; }
    virtual unique_ptr<Match> clone() const = 0;
    virtual MatchKind getKind() const = 0;
    virtual bool allowsDraw() const { return false; } // Knockout matches need a winner.
    void validateResult(const Result& result) const;
    void setResult(const Result& result);
    ostream& printWithOpponents(ostream& out, const string& left, const string& right) const;
    friend ostream& operator<<(ostream& out, const Match& match);
};

class Qualifier final : public Match {

public:

    Qualifier(int id, int left, int right) : Match(id, left, right, 0) {}
    unique_ptr<Match> clone() const override;
    MatchKind getKind() const override { return MatchKind::Qualifier; }
    bool allowsDraw() const override { return true; }
};

class Elimination final : public Match {

public:

    Elimination(int id, int left, int right, int round);
    unique_ptr<Match> clone() const override;
    MatchKind getKind() const override { return MatchKind::Elimination; }
};

class Final final : public Match {

public:

    Final(int id, int left, int right, int round);
    unique_ptr<Match> clone() const override;
    MatchKind getKind() const override { return MatchKind::Final; }
};

#endif // ESPORTS_DOMAIN_H
