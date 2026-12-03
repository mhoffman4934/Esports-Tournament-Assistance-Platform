//Console Operation and File System Header


#ifndef ESPORTS_CONSOLE_H
#define ESPORTS_CONSOLE_H

#include "Tournament.h"
#include <filesystem>
#include <initializer_list>

using namespace std;

class Console {
private:
    Tournament event_; // [Memory] Console owns this tournament by value and destroys it with its other members.
    filesystem::path primary_;
    bool dirty_ = false;
    bool primaryUsable_ = true;
    string fileStatus_ = "No file loaded.";

    // [Memory] The menu borrows its labels/The handler selects a member function on this console.
    template <class Handler>
    void submenu(const char* title, initializer_list<const char*> choices, Handler handler);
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
    explicit Console(filesystem::path file);
    int run();
};

#endif // ESPORTS_CONSOLE_H
