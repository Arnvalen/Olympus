#include "language.h"

#include "load-text-helper.h"

#include "xml-parser.h"
#include "eng-parser.h"
#include "game-dir.h"

#include <filesystem>
#include <fstream>
#include <vector>

eLanguage Language::sCurrent = eLanguage::french;
Language::eTexts Language::sTexts[static_cast<int>(eLanguage::count)];

namespace {
std::string englishDir() {
    return GameDir::exeDir() + "../Text/English/";
}

bool exists(const std::string& path) {
    std::error_code ec;
    return std::filesystem::exists(path, ec);
}
}

const std::string& Language::text(const std::string& key) {
    return texts().fText[key];
}

const std::string& Language::zeusText(const int g, const int s) {
    return texts().fZeusText[g][s];
}

const MM& Language::zeusMM(const int id) {
    return texts().fZeusMM[id];
}

bool Language::loaded() {
    return texts().fLoaded;
}

bool Language::load() {
    return load(sCurrent);
}

bool Language::load(const eLanguage lang) {
    auto& t = sTexts[static_cast<int>(lang)];
    if(t.fLoaded) return false;
    t.fLoaded = true;
    loadFrench(t);
    if(lang == eLanguage::english) loadEnglish(t);
    return true;
}

int Language::indexOf(const int g, const int n, const std::string& text) {
    if(text.empty()) return -1;
    for(int l = 0; l < static_cast<int>(eLanguage::count); l++) {
        load(static_cast<eLanguage>(l));
        auto& group = sTexts[l].fZeusText[g];
        for(int i = 0; i < n; i++) {
            const auto it = group.find(i);
            if(it != group.end() && it->second == text) return i;
        }
    }
    return -1;
}

void Language::loadFrench(eTexts& t) {
    if(!EngParser::sParse(t.fZeusText, GameDir::path("Zeus_Text.eng")))
        XmlParser::sParse(t.fZeusText, GameDir::exeDir() + "../Zeus_Text.xml");
    if(!EngParser::sParse(t.fZeusMM, GameDir::path("Zeus_MM.eng")))
        XmlParser::sParse(t.fZeusMM, GameDir::exeDir() + "../Zeus_MM.xml");
    LoadTextHelper::load(GameDir::exeDir() + "../Text/language.txt", t.fText);
}

void Language::loadEnglish(eTexts& t) {
    const auto dir = englishDir();

    std::map<int, std::map<int, std::string>> text;
    XmlParser::sParse(text, dir + "Zeus_Text.xml");
    for(auto& g : text) {
        for(auto& s : g.second) t.fZeusText[g.first][s.first] = s.second;
    }

    // Adventure texts: the titles come with the engine, the rest from an
    // optional Zeus_MM.eng (an English game's own, or a translation).
    const auto merge = [&t](const std::map<int, MM>& mms) {
        for(const auto& m : mms) {
            auto& to = t.fZeusMM[m.first];
            if(!m.second.fTitle.empty()) to.fTitle = m.second.fTitle;
            if(!m.second.fSubtitle.empty()) to.fSubtitle = m.second.fSubtitle;
            if(!m.second.fContent.empty()) to.fContent = m.second.fContent;
        }
    };
    const auto mmXml = dir + "Zeus_MM.xml";
    if(exists(mmXml)) {
        std::map<int, MM> mm;
        XmlParser::sParse(mm, mmXml);
        merge(mm);
    }
    const auto mmEng = dir + "Zeus_MM.eng";
    if(exists(mmEng)) {
        std::map<int, MM> mm;
        EngParser::sParse(mm, mmEng);
        merge(mm);
    }

    LoadTextHelper::load(dir + "language.txt", t.fText);
}

std::string Language::eventMessagesPath() {
    if(english()) {
        const auto path = englishDir() + "Zeus eventmsg.txt";
        if(exists(path)) return path;
    }
    return GameDir::path("Model/Zeus eventmsg.txt");
}

std::string Language::customName(const std::string& name) {
    static const auto names = [] {
        std::vector<std::pair<std::string, std::string>> result;
        std::ifstream file(englishDir() + "names.txt"); // French=English
        std::string line;
        while(std::getline(file, line)) {
            if(!line.empty() && line.back() == '\r') line.pop_back();
            const auto eq = line.find('=');
            if(eq == std::string::npos) continue;
            result.push_back({line.substr(0, eq), line.substr(eq + 1)});
        }
        return result;
    }();
    for(const auto& n : names) {
        const auto& from = english() ? n.first : n.second;
        if(name == from) return english() ? n.second : n.first;
    }
    return name;
}

std::string Language::adventurePath(const std::string& path) {
    if(!english()) return "";
    const auto name = path.substr(path.find_last_of("/\\") + 1);
    const auto result = englishDir() + "Adventures/" + name;
    return exists(result) ? result : "";
}
