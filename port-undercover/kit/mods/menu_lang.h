// menu_lang.h - the settings menu in the game's language (menu_lang.cpp).
#pragma once
#include <string>

// 0 English, 1 Russian, 2 Chinese (the game's registry Language, or RECOMP_MENU_LANG).
int mods_menu_lang();
// True when the game is Russian (or RECOMP_MENU_LANG=ru): the menu then shows its Russian strings.
bool mods_menu_russian();
// True when the game is Chinese (or RECOMP_MENU_LANG=zh): the menu then shows its Chinese strings.
bool mods_menu_chinese();
// The text to show for an English menu string: its translation when one is known, else as is.
std::string mods_menu_tr(const std::string &en);
// A translation from a manifest (label_ru, help_ru) and, choice by choice, choices_ru.
void mods_menu_tr_add(const std::string &en, const std::string &ru);
void mods_menu_tr_add_choices(const std::string &en, const std::string &ru);
// The Chinese translation from a manifest (label_zh, help_zh, choices_zh).
void mods_menu_tr_add_zh(const std::string &en, const std::string &zh);
void mods_menu_tr_add_zh_choices(const std::string &en, const std::string &zh);
