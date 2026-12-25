#pragma once
// The Retro-Go build stores games in save states instead (see main.cpp)
struct Preferences
{
    void begin(const char *name, bool read_only) {}
};
