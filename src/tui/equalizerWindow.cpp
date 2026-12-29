#include "tui/equalizerWindow.hpp"
#include <ncurses.h>
#include <string>
#include <vector>
#include "core/player.hpp"

EqualizerWindow::EqualizerWindow(WINDOW* window) : isFocused(false), win(window), index(0)
{
    equalizerValues = {0, 0, 0, 0, 0};
    equalizerFrequencies = {"60Hz", "230Hz", "910Hz", "3.6kHz", "14.0kHz"};
    setEqualizerValues(equalizerValues.data());

    int height, width;
    getmaxyx(win, height, width);

    int totalTextWidth = 0;

    for (std::basic_string<char> const& s : equalizerFrequencies)
    {
        totalTextWidth += s.length();
    }

    int spacing = (width - totalTextWidth) / 6;
    int x = spacing;

    for (std::basic_string<char> const& s : equalizerFrequencies)
    {
        mvwprintw(win, height - 3, x - s.size() / 2, "%s", s.c_str());
        mvwprintw(win, height - 5, x, "_");
        mvwprintw(win, 3, x, "_");
        x += s.length() + spacing;
    }
}

EqualizerWindow::~EqualizerWindow()
{
    delwin(win);
}

void EqualizerWindow::updateWindow()
{
    box(win, 0, 0);

    if (isFocused)
    {
        wattron(win, COLOR_PAIR(1) | A_BOLD);
    }

    mvwaddstr(win, 0, 2, "[3] Equalizer");

    if (isFocused)
    {
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
    }

    int height, width;
    getmaxyx(win, height, width);

    int totalTextWidth = 0;

    for (const std::string& s : equalizerFrequencies)
    {
        totalTextWidth += s.length();
    }

    int spacing = (width - totalTextWidth) / 6;

    int x = spacing;

    for (int i = 0; i < 5; i++)
    {
        // Keep the space at the end of the string so that old strings that are longer than the current one do not overlap
        mvwprintw(win, 2, x - 1, "%sdB ", std::to_string(equalizerValues[i]).c_str());

        if (i == index && isFocused)
        {
            wattron(win, COLOR_PAIR(4) | A_BOLD);
        }

        mvwprintw(win, height - 3, x - equalizerFrequencies[i].size() / 2, "%s",
                  equalizerFrequencies[i].c_str());

        if (i == index)
        {
            wattroff(win, COLOR_PAIR(4) | A_BOLD);
        }

        x += equalizerFrequencies[i].length() + spacing;
    }

    int barHeight = height - 8;
    x = spacing;

    for (int i = 0; i < 5; i++)
    {
        int fill = ((equalizerValues[i] + 15) * barHeight) / 30;

        for (int y = height - 5; y > 3; y--)
        {
            if (y >= height - 5 - fill)
            {
                wattron(win, COLOR_PAIR(4) | A_BOLD);
                mvwaddch(win, y, x, ' ');
                wattroff(win, COLOR_PAIR(4) | A_BOLD);
            }
            else
            {
                mvwaddch(win, y, x, '.');
            }
        }

        x += equalizerFrequencies[i].length() + spacing;
    }

    wrefresh(win);
}

void EqualizerWindow::increaseIndex()
{
    if (index < 4)
    {
        index += 1;
    }
}

void EqualizerWindow::decreaseIndex()
{
    if (index > 0)
    {
        index -= 1;
    }
}

void EqualizerWindow::increaseValue()
{
    if (equalizerValues[index] < 15)
    {
        equalizerValues[index]++;
        setEqualizerValues(equalizerValues.data());
    }
}

void EqualizerWindow::decreaseValue()
{
    if (equalizerValues[index] > -15)
    {
        equalizerValues[index]--;
        setEqualizerValues(equalizerValues.data());
    }
}