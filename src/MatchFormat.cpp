#include "MatchFormat.h"

#include <istream>
#include <limits>
#include <memory>
#include <ostream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

///////////////////////////////////////////////////
							// [Memory] Return a stage label backed by a string literal.
const char* stageName(MatchKind kind) {
    switch (kind) {
        case MatchKind::Qualifier:
            return "Qualifier";
        case MatchKind::Elimination:
            return "Elimination";
        case MatchKind::Final:
            return "Final";
    }

    throw logic_error("Unknown match type.");
}

///////////////////////////////////////////////////
							// Check an int addition before changing a ranking record.
void checkRankingChange(int total, int change) {
    const bool aboveMaximum = change > 0 && total > numeric_limits<int>::max() - change;
    const bool belowMinimum = change < 0 && total < numeric_limits<int>::min() - change;

    if (aboveMaximum || belowMinimum) {
        throw overflow_error("This score would exceed the supported range for ranking totals.");
    }
}

} // namespace

///////////////////////////////////////////////////
								// Validate both supplied scores through the same setter used for input.
Result::Result(int left, int right) { setScores(left, right); }

///////////////////////////////////////////////////
								// Check both scores before changing either one.
void Result::setScores(int left, int right) {
    if (left < 0 || right < 0) {
        throw invalid_argument("Scores cannot be negative.");
    }

    leftScore = left;
    rightScore = right;
}

///////////////////////////////////////////////////
								// Parse one A-B score. A malformed line leaves the previous score intact.
istream& operator>>(istream& in, Result& result) {
    string line;

    if (!getline(in, line)) {
        return in;
    }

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

///////////////////////////////////////////////////
									// Write the score as A-B using its read-only getters.
ostream& operator<<(ostream& out, const Result& result) {
    return out << result.getLeft() << '-' << result.getRight();
}

///////////////////////////////////////////////////
									// Start the entrant at zero points under a positive ID.
RankingRecord::RankingRecord(int entrantId) : participantId(entrantId) {
    if (participantId <= 0) {
        throw invalid_argument("Participant ID must be positive.");
    }
}

///////////////////////////////////////////////////
									// Return updated totals so the old ranking key can still be removed.
RankingRecord RankingRecord::afterGame(int scored, int conceded) const {
    if (scored < 0 || conceded < 0) {
        throw invalid_argument("Scores cannot be negative.");
    }

    const int scoreChange = scored - conceded;
    checkRankingChange(scoreDifference, scoreChange);
    RankingRecord updated(*this);

    if (scored > conceded) {
        checkRankingChange(getPoints(), 3);
        ++updated.wins;
    } else if (scored == conceded) {
        checkRankingChange(getPoints(), 1);
        ++updated.draws;
    } else {
        checkRankingChange(losses, 1);
        ++updated.losses;
    }

    updated.scoreDifference += scoreChange;
    return updated;
}

///////////////////////////////////////////////////
									// Higher points rank first, then higher score difference, then the lower ID.
bool RankingRecord::operator<(const RankingRecord& other) const {
    if (getPoints() != other.getPoints()) {
        return getPoints() > other.getPoints();
    }

    if (scoreDifference != other.scoreDifference) {
        return scoreDifference > other.scoreDifference;
    }

    return participantId < other.participantId;
}

///////////////////////////////////////////////////
											// Require a positive match ID and two different participant IDs.
Match::Match(int id, int leftId, int rightId, int round)
    : matchId(id), leftEntrantId(leftId), rightEntrantId(rightId), roundNumber(round) {
    if (id <= 0 || leftId <= 0 || rightId <= 0 || leftId == rightId) {
        throw invalid_argument("A match needs a positive ID and two different entrants.");
    }
}

///////////////////////////////////////////////////
											// [Memory] Copy the qualifier with its score and draw rule.
OwningPtr<Match> PoolPlay::clone() const { return make_unique<PoolPlay>(*this); }

///////////////////////////////////////////////////
													// Elimination rounds start at one.
Elimination::Elimination(int id, int left, int right, int round) : Match(id, left, right, round) {
    if (round < 1) {
        throw invalid_argument("Playoff rounds start at 1.");
    }
}

///////////////////////////////////////////////////
											// [Memory] Copy this elimination match with its round and result.
OwningPtr<Match> Elimination::clone() const { return make_unique<Elimination>(*this); }

///////////////////////////////////////////////////
											// A final must belong to a playoff round.
Final::Final(int id, int left, int right, int round) : Match(id, left, right, round) {
    if (round < 1) {
        throw invalid_argument("Playoff rounds start at 1.");
    }
}

///////////////////////////////////////////////////
											// [Memory] Preserve the final's match type when copying a bracket.
OwningPtr<Match> Final::clone() const { return make_unique<Final>(*this); }

///////////////////////////////////////////////////
											// Ask the concrete match whether it allows a draw. A result can be entered once.
void Match::validateResult(const Result& result) const {
    if (recordedResult) {
        throw logic_error("This match already has a result.");
    }

    if (!allowsDraw() && result.isDraw()) {
        throw invalid_argument("A playoff match needs a winner. Enter the tiebreak score.");
    }
}

///////////////////////////////////////////////////
											// Store the score only after the match rules accept it.
void Match::setResult(const Result& result) {
    validateResult(result);
    recordedResult = result;								 // [Memory] Copy the score by value into this match's optional storage.
}

///////////////////////////////////////////////////
													// Show the two opponents on one line with the stage and score.
ostream& Match::printWithOpponents(ostream& out, const string& left, const string& right) const {
    out << "Match " << getId() << " [" << stageName(getKind());

    if (getRound()) {
        out << ", round " << getRound();
    }

    out << "] " << left << " vs " << right;
    const auto& score = getResult();

    if (score) {
        return out << " | " << *score;
    }

    return out << " | scheduled";
}

///////////////////////////////////////////////////
													// A standalone match can identify its opponents by ID without a tournament lookup.
ostream& operator<<(ostream& out, const Match& match) {
    return match.printWithOpponents(out, "#" + to_string(match.getLeftId()), "#" + to_string(match.getRightId()));
}
