#pragma once
#include <ncurses.h>

#include "tui/tuiComponent.hpp"
#include <string>
#include <vector>

class EqualizerWindow : public TuiComponent
{
    public:
        EqualizerWindow(WINDOW* window);
        ~EqualizerWindow();

        void updateWindow() override;
        bool isFocused;
        std::vector<int> equalizerValues;
        void increaseIndex();
        void decreaseIndex();
        void increaseValue();
        void decreaseValue();

    private:
        WINDOW *win;
        std::vector<std::string> equalizerFrequencies;
        int index;
};
