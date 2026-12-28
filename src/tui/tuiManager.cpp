#include "tui/tuiManager.hpp"

#include <ncurses.h>

#include "tui/equalizerWindow.hpp"
#include "tui/libraryWindow.hpp"
#include "tui/playerWindow.hpp"

TuiManager::TuiManager()
{
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    start_color();
    use_default_colors();
    curs_set(0);
    timeout(100);
    getmaxyx(stdscr, height, width);

    init_pair(1, COLOR_GREEN, -1);
    init_pair(2, COLOR_YELLOW, -1);
    init_pair(3, COLOR_RED, -1);
    init_pair(4, COLOR_WHITE, COLOR_BLUE);
    init_pair(5, COLOR_WHITE, COLOR_GREEN);
    init_pair(6, COLOR_WHITE, COLOR_YELLOW);
    init_pair(7, COLOR_WHITE, COLOR_RED);
}

TuiManager::~TuiManager()
{
    endwin();
}

void TuiManager::addComponent(std::unique_ptr<TuiComponent> component)
{
    components.push_back(std::move(component));
}

void TuiManager::display()
{
    int ch;
    bool isRunning{true};
    refresh();

    while (isRunning)
    {
        for (std::unique_ptr<TuiComponent> &component : components)
        {
            component->updateWindow();
        }

        ch = getch();

        if (ch == 'q')
        {
            isRunning = false;
        }
        else
            if (ch == '1')
            {
                for (std::unique_ptr<TuiComponent> &component : components)
                {
                    if (PlayerWindow * player = dynamic_cast<PlayerWindow * >(component.get()))
                    {
                        player->isFocused = false;
                    }

                    if (LibraryWindow * library = dynamic_cast<LibraryWindow * >(component.get()))
                    {
                        library->isFocused = true;
                    }

                    if (EqualizerWindow * equalizer = dynamic_cast<EqualizerWindow * >(component.get()))
                    {
                        equalizer->isFocused = false;
                    }
                }
            }

            else
                if (ch == '2')
                {
                    for (std::unique_ptr<TuiComponent> &component : components)
                    {
                        if (PlayerWindow * player = dynamic_cast<PlayerWindow * >(component.get()))
                        {
                            player->isFocused = true;
                        }

                        if (LibraryWindow * library = dynamic_cast<LibraryWindow * >(component.get()))
                        {
                            library->isFocused = false;
                        }

                        if (EqualizerWindow * equalizer = dynamic_cast<EqualizerWindow * >(component.get()))
                        {
                            equalizer->isFocused = false;
                        }
                    }
                }
                else
                    if (ch == '3')
                    {
                        for (std::unique_ptr<TuiComponent> &component : components)
                        {
                            if (PlayerWindow * player = dynamic_cast<PlayerWindow * >(component.get()))
                            {
                                player->isFocused = false;
                            }

                            if (LibraryWindow * library = dynamic_cast<LibraryWindow * >(component.get()))
                            {
                                library->isFocused = false;
                            }

                            if (EqualizerWindow * equalizer = dynamic_cast<EqualizerWindow * >(component.get()))
                            {
                                equalizer->isFocused = true;
                            }
                        }
                    }
                    else
                    {
                        for (std::unique_ptr<TuiComponent> &component : components)
                        {
                            if (LibraryWindow * library = dynamic_cast<LibraryWindow * >(component.get()))
                            {
                                if (library->isFocused)
                                {
                                    if (ch == 'w' or ch == KEY_UP)
                                    {
                                        library->decreaseIndex();
                                    }
                                    else
                                        if (ch == 's' or ch == KEY_DOWN)
                                        {
                                            library->increaseIndex();
                                        }
                                        else
                                            if (ch == 'e' or ch == KEY_ENTER or ch == '\n')
                                            {
                                                library->selectAudio();
                                            }
                                }
                            }

                            if (PlayerWindow * player = dynamic_cast<PlayerWindow * >(component.get()))
                            {
                                if (player->isFocused)
                                {
                                    if (ch == 'w' or ch == KEY_UP)
                                    {
                                        player->decreaseIndex();
                                    }
                                    else
                                        if (ch == 's' or ch == KEY_DOWN)
                                        {
                                            player->increaseIndex();
                                        }
                                        else
                                            if (ch == 'd' or ch == KEY_RIGHT)
                                            {
                                                player->changeVolume(false);
                                            }
                                            else
                                                if (ch == 'a' or ch == KEY_LEFT)
                                                {
                                                    player->changeVolume(true);
                                                }
                                                else
                                                    if (ch == 'e' or ch == KEY_ENTER or ch == '\n')
                                                    {
                                                        if (player->getIndex() == 1)
                                                        {
                                                            player->increaseAutoPlay();
                                                        }
                                                        else
                                                            if (player->getIndex() == 0)
                                                            {
                                                                player->togglePause();
                                                            }
                                                    }
                                }
                            }

                            if (EqualizerWindow * equalizer = dynamic_cast<EqualizerWindow * >(component.get()))
                            {
                                if (equalizer->isFocused)
                                {
                                    if (ch == 'd' or ch == KEY_RIGHT)
                                    {
                                        equalizer->increaseIndex();
                                    }
                                    else
                                        if (ch == 'a' or ch == KEY_LEFT)
                                        {
                                            equalizer->decreaseIndex();
                                        }
                                        else
                                            if (ch == 'w' or ch == KEY_UP)
                                            {
                                                equalizer->increaseValue();
                                            }
                                            else
                                                if (ch == 's' or ch == KEY_DOWN)
                                                {
                                                    equalizer->decreaseValue();
                                                }
                                }
                            }
                        }
                    }
    }
}

WINDOW *TuiManager::createWindow(int height, int width, int y, int x)
{
    WINDOW* window = newwin(height, width, y, x);

    if (height > 1)
    {
        box(window, 0, 0);
    }

    wrefresh(window);
    return window;
}
