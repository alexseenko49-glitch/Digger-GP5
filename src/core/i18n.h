// core/i18n.h — ru/uk/en localisation.
//
// The game is written with Russian source strings (like the original). tr() translates a
// Russian string into the current language using the original game's dictionaries
// (assets/i18n/uk.tsv, en.tsv) with the same algorithm: longest-key-first substring
// replacement that never splits a Cyrillic word. Results are cached.
// All text drawn through core::drawText() is translated automatically.
#pragma once
#include <string>

namespace core::i18n {

enum class Lang { RU = 0, UK = 1, EN = 2 };

void init();                       // loads dictionaries for the current language
void setLang(Lang l);              // switches language (reloads dictionary, clears cache)
Lang lang();
const char* langCode();            // "ru" | "uk" | "en"
const std::string& tr(const std::string& ru);

}  // namespace core::i18n

namespace core {
inline const std::string& tr(const std::string& s) { return i18n::tr(s); }
}
