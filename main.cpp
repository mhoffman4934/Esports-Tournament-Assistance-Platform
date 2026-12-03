//Marcin Hoffman
//Main driver file for Esports Tournement Handler
//12/3/2026
// Console driver. An optional filename lets you keep independent tournament saves.
#include "Console.h"
#include <iostream>

using namespace std;

// ---------------------------
// [Memory] Borrow argv to select a save file and start the console.
int main(int argc, char* argv[]) {
    if (argc > 2) {
        cerr << "Usage: esports [tournament-file]\n";
        return 2;
    }
    // [Memory] app has automatic lifetime. Leaving main destroys it and releases the tournament it owns.
    Console app(argc == 2 ? argv[1] : "tournament.txt");
    return app.run();
}
