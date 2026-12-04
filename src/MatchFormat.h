// Match stages, scores, and ranking records.
#ifndef ESPORTS_MATCH_FORMAT_H
#define ESPORTS_MATCH_FORMAT_H

#include "OwningPtr.h"

#include <iosfwd>
#include <optional>
#include <string>

using namespace std;

				// A match score is entered and displayed in left-right order, for example 3-1.
class Result {
private:
   				 // [Memory] A Result stores both scores directly inside the object.
    int leftScore = 0;
    int rightScore = 0;

public:
    Result() = default;					 // Start at 0-0 until a score is entered.
    Result(int left, int right);
    int getLeft() const { return leftScore; }
    int getRight() const { return rightScore; }
    bool isDraw() const { return leftScore == rightScore; }
    void setScores(int left, int right);
    								// [Memory] The friend operators borrow their arguments. Only input changes the score.
    friend istream& operator>>(istream& in, Result& result);
    friend ostream& operator<<(ostream& out, const Result& result);
};

class RankingRecord { 						// A record keeps the same ID as its totals change after each qualifier.

private:
    int participantId;
    int wins = 0;
    int draws = 0;
    int losses = 0;
    int scoreDifference = 0;

public:
    explicit RankingRecord(int entrantId);
    int getParticipantId() const { return participantId; }
    int getWins() const { return wins; }
    int getDraws() const { return draws; }
    int getLosses() const { return losses; }
    int getDifference() const { return scoreDifference; }
    int getPoints() const { return 3 * wins + draws; }
    RankingRecord afterGame(int scored, int conceded) const;
    bool operator<(const RankingRecord& other) const;
};

enum class MatchKind { Qualifier, Elimination, Final };

class Match {
private:
  								  // [Memory] A match stores participant IDs by value. The roster owns the actual participants.
    int matchId;
    int leftEntrantId;
    int rightEntrantId;
    int roundNumber;
    optional<Result> recordedResult;				 // [Memory] An engaged optional holds its Result inside the Match object.

protected:
    Match(int id, int leftId, int rightId, int round);

public:
   								 // [Memory] The match map can destroy a Qualifier, Elimination, or Final through a Match pointer.
    virtual ~Match() = default;
    int getId() const { return matchId; }
    int getLeftId() const { return leftEntrantId; }
    int getRightId() const { return rightEntrantId; }
    int getRound() const { return roundNumber; }
    const optional<Result>& getResult() const { return recordedResult; }		 // [Memory] Borrows this match's result slot.
    bool involves(int id) const { return leftEntrantId == id || rightEntrantId == id; }
    virtual OwningPtr<Match> clone() const = 0;
    virtual MatchKind getKind() const = 0;
    virtual bool allowsDraw() const { return false; }					 // Knockout matches need a winner.
    void validateResult(const Result& result) const;
    void setResult(const Result& result);
    ostream& printWithOpponents(ostream& out, const string& left, const string& right) const;
    friend ostream& operator<<(ostream& out, const Match& match);
};

class PoolPlay final : public Match {
public:
    PoolPlay(int id, int left, int right) : Match(id, left, right, 0) {}
    virtual ~PoolPlay() override = default;
    virtual OwningPtr<Match> clone() const override;
    virtual MatchKind getKind() const override { return MatchKind::Qualifier; }
    virtual bool allowsDraw() const override { return true; }
};

										// The scheduler, menu, and save files call this pre-playoff match a qualifier.
using Qualifier = PoolPlay;

class Elimination final : public Match {
public:
    Elimination(int id, int left, int right, int round);
    virtual ~Elimination() override = default;
    virtual OwningPtr<Match> clone() const override;
    virtual MatchKind getKind() const override { return MatchKind::Elimination; }
};

class Final final : public Match {
public:
    Final(int id, int left, int right, int round);
    virtual ~Final() override = default;
    virtual OwningPtr<Match> clone() const override;
    virtual MatchKind getKind() const override { return MatchKind::Final; }
};

#endif // ESPORTS_MATCH_FORMAT_H
