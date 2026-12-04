// Tournament menu and save-file actions.

#ifndef ESPORTS_MENU_H
#define ESPORTS_MENU_H

#include "Tournament.h"
#include <filesystem>
#include <initializer_list>
#include <string>

using namespace std;

class Menu {
private:
    Tournament event;									 // [Memory] Menu owns this tournament by value and destroys it with its other members.
    filesystem::path primaryFile;
    bool hasUnsavedChanges = false;
    bool canSavePrimary = true;
    string fileStatus = "No file loaded.";

											    // [Memory] The menu borrows its labels. The handler is a pointer to a Menu member function.
    template <class Handler>
    void submenu(const char* titlePtr, initializer_list<const char*> choices, Handler handlerPtr);
    void registerEntry(int choice);
    void search(int choice) const;
    void update(int choice);
    void remove(int choice);
    void matches(int choice);
    void reports(int choice) const;
    void files(int choice);
    void performance(int choice) const;
    void demo(int choice);
    void loadPrimary();
    void savePrimary();

public:
    explicit Menu(filesystem::path file);
    int run();
};

#endif // ESPORTS_MENU_H
