#include "schillo-bible.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <obs-module.h>

// Simple JSON parser (no external dependency needed for our structured format)
// Bible files use this format:
// { "version": "LSG", "books": { "Genèse": { "1": { "1": "Au commencement..." } } } }

namespace Schillo {

// ── Minimal JSON helpers ─────────────────────────────────────────────────────

static std::string jsonExtract(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\"";
    size_t pos = json.find(searchKey);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos);
    if (pos == std::string::npos) return "";
    pos++;
    while (pos < json.size() && isspace(json[pos])) pos++;
    if (json[pos] == '"') {
        size_t start = pos + 1;
        size_t end = json.find('"', start);
        return json.substr(start, end - start);
    }
    return "";
}

// ── BibleManager singleton ───────────────────────────────────────────────────

BibleManager& BibleManager::instance() {
    static BibleManager inst;
    return inst;
}

void BibleManager::loadVersions(const std::string& dataDir) {
    // Expected structure: dataDir/versions.json listing all versions
    // dataDir/lsg.json, dataDir/kjv.json, etc.
    std::string indexPath = dataDir + "/versions.json";
    std::ifstream f(indexPath);
    if (!f.is_open()) {
        blog(LOG_WARNING, "[Schillo] Cannot open versions index: %s", indexPath.c_str());
        return;
    }
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());

    // Parse versions array manually (simple format)
    // versions.json: [{"id":"LSG","name":"Louis Segond","language":"fr","file":"lsg.json"}, ...]
    size_t pos = 0;
    while ((pos = content.find("{", pos)) != std::string::npos) {
        size_t end = content.find("}", pos);
        if (end == std::string::npos) break;
        std::string entry = content.substr(pos, end - pos + 1);

        BibleVersion v;
        v.id       = jsonExtract(entry, "id");
        v.name     = jsonExtract(entry, "name");
        v.language = jsonExtract(entry, "language");
        std::string file = jsonExtract(entry, "file");
        v.filename = dataDir + "/" + file;

        if (!v.id.empty()) {
            m_versions[v.id] = v;
            blog(LOG_INFO, "[Schillo] Found version: %s (%s)", v.id.c_str(), v.name.c_str());
        }
        pos = end + 1;
    }

    // Auto-select first version
    if (!m_versions.empty() && m_activeVersion.empty()) {
        m_activeVersion = m_versions.begin()->first;
        loadVersionFile(m_versions.begin()->second);
    }
}

void BibleManager::loadVersionFile(const BibleVersion& v) {
    blog(LOG_INFO, "[Schillo] Loading Bible: %s from %s", v.id.c_str(), v.filename.c_str());
    std::ifstream f(v.filename);
    if (!f.is_open()) {
        blog(LOG_WARNING, "[Schillo] Cannot open Bible file: %s", v.filename.c_str());
        return;
    }

    // Parse full JSON — simplified streaming parser
    // Format: {"books":{"Genèse":{"1":{"1":"text","2":"text"},"2":{...}},...}}
    std::string json((std::istreambuf_iterator<char>(f)),
                      std::istreambuf_iterator<char>());

    VerseMap& vm = m_data[v.id];

    // State machine parser
    enum State { SEEK_BOOK, IN_BOOK, SEEK_CHAPTER, IN_CHAPTER, SEEK_VERSE, IN_VERSE };
    // For simplicity we use string scanning approach
    size_t pos = 0;
    std::string currentBook, currentChapter;

    auto skipWS = [&]() {
        while (pos < json.size() && isspace(json[pos])) pos++;
    };
    auto readString = [&]() -> std::string {
        skipWS();
        if (pos >= json.size() || json[pos] != '"') return "";
        pos++;
        std::string s;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\') pos++;
            s += json[pos++];
        }
        pos++; // closing "
        return s;
    };

    // Navigate to "books" key
    pos = json.find("\"books\"");
    if (pos == std::string::npos) return;
    pos = json.find('{', pos + 7);
    if (pos == std::string::npos) return;
    pos++; // enter books object

    int bookDepth = 1;
    while (pos < json.size() && bookDepth > 0) {
        skipWS();
        if (json[pos] == '}') { bookDepth--; pos++; break; }
        if (json[pos] == ',') { pos++; continue; }

        // Read book name
        currentBook = readString();
        if (currentBook.empty()) { pos++; continue; }
        skipWS();
        if (pos >= json.size() || json[pos] != ':') continue;
        pos++;
        skipWS();
        if (pos >= json.size() || json[pos] != '{') continue;
        pos++; // enter chapters

        // Read chapters
        while (pos < json.size()) {
            skipWS();
            if (json[pos] == '}') { pos++; break; }
            if (json[pos] == ',') { pos++; continue; }

            currentChapter = readString();
            if (currentChapter.empty()) { pos++; continue; }
            int chNum = std::stoi(currentChapter);
            skipWS();
            if (pos >= json.size() || json[pos] != ':') continue;
            pos++;
            skipWS();
            if (pos >= json.size() || json[pos] != '{') continue;
            pos++; // enter verses

            // Read verses
            while (pos < json.size()) {
                skipWS();
                if (json[pos] == '}') { pos++; break; }
                if (json[pos] == ',') { pos++; continue; }

                std::string vNum = readString();
                if (vNum.empty()) { pos++; continue; }
                skipWS();
                if (pos >= json.size() || json[pos] != ':') continue;
                pos++;
                std::string text = readString();
                vm[currentBook][chNum][std::stoi(vNum)] = text;
            }
        }
    }
    blog(LOG_INFO, "[Schillo] Loaded %zu books for version %s",
         vm.size(), v.id.c_str());
}

bool BibleManager::setActiveVersion(const std::string& versionId) {
    auto it = m_versions.find(versionId);
    if (it == m_versions.end()) return false;
    m_activeVersion = versionId;
    if (m_data.find(versionId) == m_data.end()) {
        loadVersionFile(it->second);
    }
    return true;
}

std::string BibleManager::getActiveVersion() const {
    return m_activeVersion;
}

std::vector<BibleVersion> BibleManager::getVersions() const {
    std::vector<BibleVersion> result;
    for (auto& [id, v] : m_versions) result.push_back(v);
    return result;
}

Verse BibleManager::getVerse(const std::string& book, int chapter, int verse) const {
    Verse v;
    v.book = book;
    v.chapter = chapter;
    v.verse = verse;
    auto dit = m_data.find(m_activeVersion);
    if (dit == m_data.end()) return v;
    auto bit = dit->second.find(book);
    if (bit == dit->second.end()) return v;
    auto cit = bit->second.find(chapter);
    if (cit == bit->second.end()) return v;
    auto vit = cit->second.find(verse);
    if (vit == cit->second.end()) return v;
    v.text = vit->second;
    v.reference = book + " " + std::to_string(chapter) + ":" + std::to_string(verse);
    return v;
}

std::vector<Verse> BibleManager::getChapter(const std::string& book, int chapter) const {
    std::vector<Verse> result;
    auto dit = m_data.find(m_activeVersion);
    if (dit == m_data.end()) return result;
    auto bit = dit->second.find(book);
    if (bit == dit->second.end()) return result;
    auto cit = bit->second.find(chapter);
    if (cit == bit->second.end()) return result;
    for (auto& [vnum, text] : cit->second) {
        Verse v;
        v.book = book; v.chapter = chapter; v.verse = vnum;
        v.text = text;
        v.reference = book + " " + std::to_string(chapter) + ":" + std::to_string(vnum);
        result.push_back(v);
    }
    return result;
}

std::vector<std::string> BibleManager::getBooks() const {
    std::vector<std::string> result;
    auto dit = m_data.find(m_activeVersion);
    if (dit == m_data.end()) return result;
    for (auto& [book, _] : dit->second) result.push_back(book);
    return result;
}

int BibleManager::getChapterCount(const std::string& book) const {
    auto dit = m_data.find(m_activeVersion);
    if (dit == m_data.end()) return 0;
    auto bit = dit->second.find(book);
    if (bit == dit->second.end()) return 0;
    return (int)bit->second.size();
}

int BibleManager::getVerseCount(const std::string& book, int chapter) const {
    auto dit = m_data.find(m_activeVersion);
    if (dit == m_data.end()) return 0;
    auto bit = dit->second.find(book);
    if (bit == dit->second.end()) return 0;
    auto cit = bit->second.find(chapter);
    if (cit == bit->second.end()) return 0;
    return (int)cit->second.size();
}

std::vector<Verse> BibleManager::search(const std::string& query, int maxResults) const {
    std::vector<Verse> result;
    auto dit = m_data.find(m_activeVersion);
    if (dit == m_data.end()) return result;

    // Case-insensitive search
    std::string q = query;
    std::transform(q.begin(), q.end(), q.begin(), ::tolower);

    for (auto& [book, chapters] : dit->second) {
        for (auto& [chNum, verses] : chapters) {
            for (auto& [vNum, text] : verses) {
                std::string ltext = text;
                std::transform(ltext.begin(), ltext.end(), ltext.begin(), ::tolower);
                if (ltext.find(q) != std::string::npos) {
                    Verse v;
                    v.book = book; v.chapter = chNum; v.verse = vNum;
                    v.text = text;
                    v.reference = book + " " + std::to_string(chNum) + ":" + std::to_string(vNum);
                    result.push_back(v);
                    if ((int)result.size() >= maxResults) return result;
                }
            }
        }
    }
    return result;
}

void BibleManager::displayVerse(const Verse& v) {
    m_history.push_back(v);
    if (m_callback) m_callback(v);
}

} // namespace Schillo
