#pragma once
#include <string>
#include <vector>
#include <map>
#include <functional>

namespace Schillo {

struct Verse {
    std::string book;
    int         chapter;
    int         verse;
    std::string text;
    std::string reference; // e.g. "Jean 3:16"
};

struct BibleVersion {
    std::string id;          // "LSG", "KJV", "NEG", "SG21", ...
    std::string name;        // "Louis Segond 1910"
    std::string language;    // "fr", "en", ...
    std::string filename;    // path to JSON file
};

class BibleManager {
public:
    static BibleManager& instance();

    /* Load all available Bible versions from data directory */
    void loadVersions(const std::string& dataDir);

    /* Get list of available versions */
    std::vector<BibleVersion> getVersions() const;

    /* Set active version */
    bool setActiveVersion(const std::string& versionId);
    std::string getActiveVersion() const;

    /* Search */
    std::vector<Verse> search(const std::string& query, int maxResults = 20) const;

    /* Direct access */
    Verse getVerse(const std::string& book, int chapter, int verse) const;
    std::vector<Verse> getChapter(const std::string& book, int chapter) const;
    std::vector<std::string> getBooks() const;
    int getChapterCount(const std::string& book) const;
    int getVerseCount(const std::string& book, int chapter) const;

    /* Callback when verse is "sent to screen" */
    using VerseCallback = std::function<void(const Verse&)>;
    void onVerseDisplayed(VerseCallback cb) { m_callback = cb; }
    void displayVerse(const Verse& v);

    /* History */
    std::vector<Verse> getHistory() const { return m_history; }
    void clearHistory() { m_history.clear(); }

private:
    BibleManager() = default;
    void loadVersionFile(const BibleVersion& v);

    std::map<std::string, BibleVersion> m_versions;
    std::string m_activeVersion;

    // book -> chapter -> verse -> text
    using VerseMap = std::map<std::string,
                    std::map<int,
                    std::map<int, std::string>>>;
    std::map<std::string, VerseMap> m_data; // versionId -> data

    VerseCallback      m_callback;
    std::vector<Verse> m_history;
};

} // namespace Schillo
