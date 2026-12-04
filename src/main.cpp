// Marcin Hoffman
// Main driver for the Esports Tournament Handler.
// 12/3/2026
//  An optional filename lets you keep independent tournament saves.
#include "Menu.h"
#include <iostream>

using namespace std;

///////////////////////////////////////////////////
										// [Memory] Read the command-line arguments to select a save file and start the menu.
int main(int argumentCount, char* argumentPtrs[]) {
    if (argumentCount > 2) {
        cerr << "Usage: esports [tournament-file]\n";
        return 2;
    }

										    // [Memory] menu has automatic lifetime. Leaving main destroys it and releases the tournament it owns.
    Menu menu(argumentCount == 2 ? argumentPtrs[1] : "tournament.txt");
    return menu.run();
}
