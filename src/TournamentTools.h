#ifndef ESPORTS_TOURNAMENT_TOOLS_H
#define ESPORTS_TOURNAMENT_TOOLS_H

#include "Tournament.h"
#include <filesystem>
#include <iosfwd>

using namespace std;

											// [Memory] Save borrows the live tournament. Load and makeDemo return a fresh tournament by value.
void saveTournament(const Tournament& tournament, const filesystem::path& file);
Tournament loadTournament(const filesystem::path& file);
Tournament makeDemo(EntryKind division);
void runBenchmarks(const filesystem::path& logFile, ostream& out);

#endif // ESPORTS_TOURNAMENT_TOOLS_H
