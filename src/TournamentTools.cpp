#include "TournamentTools.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <deque>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <ostream>
#include <random>
#include <sstream>
#include <utility>

using namespace std;

///////////////////////////////////////////////////
										// Seed five entrants, one completed draw, and one scheduled qualifier.
Tournament makeDemo(EntryKind division) {
  										  // [Memory] These string arrays own the team names, solo names, and roles.
    const array<string, 5> teams{
        "Lantern Foxes", "Orbit Owls", "Copper Comets", "Quartz Kites", "Prism Lynx"
    };
    const array<string, 5> players{
        "Pixel Wren", "Kite Byte", "Echo Mint", "Nova Finch", "Cobalt Ray"
    };
    const array<string, 5> roles{"Flex", "Support", "Scout", "Anchor", "Striker"};

										    // [Memory] Players copy their handles from these string literals.
    constexpr const char* handlePtrs[5][5] = {
        {"Ember", "Flint", "Vesper", "Drift", "Fable"},
        {"Quill", "Lumen", "Aster", "Talon", "Nimbus"},
        {"Delta", "Alloy", "Spark", "Helix", "Beacon"},
        {"Gale", "Reed", "Finch", "Cirrus", "Loft"},
        {"Prism", "Echo", "Glint", "Dash", "Onyx"}
    };
    Tournament demo;

    for (int i = 0; i < 5; ++i) {
										        // [Memory] Each make_unique allocates one entrant. The demo tournament takes ownership.
        if (division == EntryKind::Team) {
            auto teamPtr = make_unique<Team>(101 + i, teams[i], 5);

            for (int slot = 0; slot < 5; ++slot) {
                teamPtr->addMember(Player(1001 + i * 5 + slot, handlePtrs[i][slot], roles[slot]));
            }

            demo.addParticipant(move(teamPtr)); // [Memory] The tournament now owns the team and its roster.
        } else {
            demo.addParticipant(make_unique<Player>(101 + i, players[i], roles[i]));
        }
    }

    demo.scheduleQualifier(101, 102);
    demo.recordNextResult(Result(2, 2));
    demo.scheduleQualifier(103, 104);
    return demo;								 // [Memory] Return-value elision or a move hands the caller the completed tournament.
}

namespace {
///////////////////////////////////////////////////
												// Measure elapsed microseconds using a steady clock.
template <class Operation>
double microseconds(const Operation& operation) {
    const auto start = chrono::steady_clock::now();
    operation();
    return chrono::duration<double, micro>(chrono::steady_clock::now() - start).count();
}
}

///////////////////////////////////////////////////
											// Time four operations at three sizes. Print each result and append it to the CSV log.
void runBenchmarks(const filesystem::path& logFile, ostream& out) {
    const bool newFile = !filesystem::exists(logFile) || filesystem::file_size(logFile) == 0;
    ofstream log;
    log.exceptions(ios::badbit | ios::failbit);
    log.open(logFile, ios::app);

    if (newFile) {
        log << "local_time,dataset_size,operation,elapsed_us,interpretation\n";
    }

    const time_t now = time(nullptr);
    ostringstream stamp;
 									   // [Memory] localtime returns a borrowed pointer to library-managed storage. put_time reads it immediately.
    stamp << put_time(localtime(&now), "%Y-%m-%d %H:%M:%S");

    out << "Elapsed microseconds per complete batch. The shuffled inputs use a fixed seed.\n";
    int64_t checksum = 0;

    for (int count : {128, 512, 2048}) {
 												       // Each batch shuffles its own entrant IDs from 1 through count.
        Tournament sample;
        deque<int> ids(static_cast<size_t>(count));
        iota(ids.begin(), ids.end(), 1);
        mt19937 random(3422);
        shuffle(ids.begin(), ids.end(), random);

												        // [Memory] The benchmark callbacks borrow their captured locals until this batch finishes.
        auto measure = [&](const char* labelPtr, const char* interpretationPtr, const auto& operation) {
            const double elapsed = microseconds(operation);
            ostringstream time;
            time << fixed << setprecision(3) << elapsed;
            out << count << " | " << labelPtr << " | " << time.str() << " us\n";
            log << stamp.str() << ',' << count << ',' << labelPtr << ',' << time.str()
                << ',' << quoted(interpretationPtr) << '\n';
        };

        measure("Register all", "Hash insertion plus BST O(h) per entrant; h can reach n.", [&] {
												            // [Memory] Each new Player has one smart-pointer owner, transferred to sample.
            for (int id : ids) {
                sample.addParticipant(make_unique<Player>(id, "Seed " + to_string(id), "Flex"));
            }
        });

        measure("Look up all IDs", "n hash lookups; average O(n) for this batch.", [&] {
            for (int id : ids) {
                checksum += sample.getParticipant(id).getId();
            }
        });

        measure("Traverse standings", "One in-order traversal emits n rankings in O(n).", [&] {
            for (const auto& row : sample.getStandings()) {
                checksum += row.getParticipantId();
            }
        });

        measure("Remove all", "No match history in this sample; each BST erase takes O(h).", [&] {
            for (int id : ids) {
                sample.removeParticipant(id);
            }
        });
    }

    log.close();
    out << "Checksum " << checksum << ". Saved measurements to " << logFile.string() << ".\n"
        << "Times depend on this machine and tree shape. They do not establish worst-case complexity.\n";
}
