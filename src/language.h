#ifndef LANGUAGE_H
#define LANGUAGE_H

#include "xml-parser.h"

// The texts of the installed game are the "French" ones here; English comes
// from Text/English and falls back on them where a text is missing.
enum class eLanguage {
    french = 0,
    english = 1,
    count
};

class Language {
public:
    static bool load(); // the texts of the current language, once
    static bool load(const eLanguage lang);
    static bool loaded();

    static eLanguage current() { return sCurrent; }
    static bool english() { return sCurrent == eLanguage::english; }
    static void setCurrent(const eLanguage lang) { sCurrent = lang; }

    // The event messages of the current language
    static std::string eventMessagesPath();

    // The translation of a fan adventure's text file, or "" if there is none
    static std::string adventurePath(const std::string& path);

    static const std::string& text(const std::string& key);

    static const std::string& zeusText(const int g, const int s);
    static const MM& zeusMM(const int id);

    // Which of the first n texts of group g this is in any language, or -1
    static int indexOf(const int g, const int n, const std::string& text);

    // A city or leader name written in an adventure, in the current language
    static std::string customName(const std::string& name);
private:
    struct eTexts {
        bool fLoaded = false;
        std::map<std::string, std::string> fText;
        std::map<int, std::map<int, std::string>> fZeusText;
        std::map<int, MM> fZeusMM;
    };

    static eTexts& texts() { return sTexts[static_cast<int>(sCurrent)]; }
    static void loadFrench(eTexts& t);
    static void loadEnglish(eTexts& t);

    static eLanguage sCurrent;
    static eTexts sTexts[static_cast<int>(eLanguage::count)];
};

// A text of the engine itself, in the current language
inline const char* uiText(const char* const french,
                          const char* const english) {
    return Language::english() ? english : french;
}

#endif // LANGUAGE_H
