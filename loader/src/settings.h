// Port settings remembered between launches (black.ini next to black.exe): what PC SETTINGS
// change. Command-line flags win over the file for that session. Test runs (--background) neither read nor
// write it.
#pragma once

#include <string>

void settings_mark_cli(const char *key); // a command-line flag set this setting: the file must not override it
void settings_cli_set(const std::string &key_value); // --set key=value: a black.ini line from the command line (tests)
void settings_cli_flag(const char *key, const std::string &value); // a command-line setting (--fov 90): black.ini's line "key = value", applied after the file and before --set lines, the file not overriding it
void settings_load();                    // after the command line, once the root folder is current
void settings_save();
void settings_dump(const std::wstring &path); // --dump-settings: every setting as black.ini lines, and the command line's keys
