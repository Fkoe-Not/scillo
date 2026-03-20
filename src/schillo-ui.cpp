#include "schillo-bible.h"
#include "schillo-server.h"
#include <obs-frontend-api.h>
#include <obs-module.h>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QListWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QLineEdit>
#include <QTextEdit>
#include <QGroupBox>
#include <QTabWidget>
#include <QScrollArea>
#include <QStatusBar>
#include <QDesktopServices>
#include <QUrl>
#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include <QFont>
#include <QToolBar>
#include <QAction>

using namespace Schillo;

// ── Main Schillo Control Panel ───────────────────────────────────────────────
class SchilloPanel : public QDialog {
    Q_OBJECT
public:
    SchilloPanel(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("✝  Schillo — Affichage Biblique");
        setMinimumSize(900, 650);
        resize(1100, 700);
        setStyleSheet(buildStyleSheet());

        buildUI();
        populateVersions();
        populateBooks();

        // Overlay URL display
        QString url = QString("http://127.0.0.1:%1").arg(
            OverlayServer::instance().port()
        );
        m_statusLabel->setText("🌐 Overlay: " + url + "  |  Ajouter comme source Browser dans OBS");
    }

private slots:
    void onVersionChanged(int) {
        std::string id = m_versionCombo->currentData().toString().toStdString();
        BibleManager::instance().setActiveVersion(id);
        populateBooks();
    }

    void onBookChanged(int) {
        populateChapters();
    }

    void onChapterChanged(int) {
        populateVerses();
    }

    void onVerseSelected(QListWidgetItem* item) {
        if (!item) return;
        int verseNum = item->data(Qt::UserRole).toInt();
        std::string book    = m_bookCombo->currentText().toStdString();
        int         chapter = m_chapterCombo->currentData().toInt();
        Verse v = BibleManager::instance().getVerse(book, chapter, verseNum);
        m_versePreview->setPlainText(
            QString::fromStdString(v.reference + "\n\n" + v.text)
        );
        m_selectedVerse = v;
    }

    void onSendToScreen() {
        if (m_selectedVerse.text.empty()) return;
        BibleManager::instance().displayVerse(m_selectedVerse);
        OverlayServer::instance().pushVerse(m_selectedVerse);
        m_statusLabel->setText("📡 Envoyé: " + QString::fromStdString(m_selectedVerse.reference));
        refreshHistory();
    }

    void onClearScreen() {
        OverlayServer::instance().clearOverlay();
        m_statusLabel->setText("🧹 Écran effacé");
    }

    void onSearch() {
        std::string query = m_searchEdit->text().toStdString();
        if (query.empty()) return;
        auto results = BibleManager::instance().search(query, 50);
        m_searchResults->clear();
        for (auto& v : results) {
            auto* item = new QListWidgetItem(
                QString::fromStdString("[" + v.reference + "]  " + v.text.substr(0, 80) + "...")
            );
            item->setData(Qt::UserRole, QVariant::fromValue(v));
            m_searchResults->addItem(item);
        }
        m_searchResults->setToolTip(
            QString("Trouvé: %1 résultats").arg(results.size())
        );
    }

    void onSearchResultSelected(QListWidgetItem* item) {
        if (!item) return;
        Verse v = item->data(Qt::UserRole).value<Verse>();
        m_selectedVerse = v;
        m_versePreview->setPlainText(
            QString::fromStdString(v.reference + "\n\n" + v.text)
        );
    }

    void onOpenOverlay() {
        QString url = QString("http://127.0.0.1:%1").arg(
            OverlayServer::instance().port()
        );
        QDesktopServices::openUrl(QUrl(url));
    }

    void onHistorySelected(QListWidgetItem* item) {
        if (!item) return;
        Verse v = item->data(Qt::UserRole).value<Verse>();
        m_selectedVerse = v;
        m_versePreview->setPlainText(
            QString::fromStdString(v.reference + "\n\n" + v.text)
        );
    }

private:
    void buildUI() {
        auto* mainLayout = new QVBoxLayout(this);
        mainLayout->setSpacing(0);
        mainLayout->setContentsMargins(0, 0, 0, 0);

        // ── Top toolbar ──────────────────────────────────────────────────
        auto* toolbar = new QWidget();
        toolbar->setObjectName("toolbar");
        auto* tbLayout = new QHBoxLayout(toolbar);
        tbLayout->setContentsMargins(12, 8, 12, 8);

        auto* logoLabel = new QLabel("✝ <b>SCHILLO</b>");
        logoLabel->setObjectName("logo");
        tbLayout->addWidget(logoLabel);

        tbLayout->addSpacing(20);

        auto* versionLabel = new QLabel("Version :");
        tbLayout->addWidget(versionLabel);
        m_versionCombo = new QComboBox();
        m_versionCombo->setMinimumWidth(180);
        connect(m_versionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &SchilloPanel::onVersionChanged);
        tbLayout->addWidget(m_versionCombo);

        tbLayout->addStretch();

        auto* btnOverlay = new QPushButton("🌐 Ouvrir Overlay");
        btnOverlay->setObjectName("btnSecondary");
        connect(btnOverlay, &QPushButton::clicked, this, &SchilloPanel::onOpenOverlay);
        tbLayout->addWidget(btnOverlay);

        mainLayout->addWidget(toolbar);

        // ── Main splitter ────────────────────────────────────────────────
        auto* splitter = new QSplitter(Qt::Horizontal);
        splitter->setHandleWidth(2);

        // Left panel: Navigation
        auto* leftPanel = new QWidget();
        leftPanel->setObjectName("leftPanel");
        auto* leftLayout = new QVBoxLayout(leftPanel);
        leftLayout->setContentsMargins(12, 12, 12, 12);
        leftLayout->setSpacing(8);

        auto* navGroup = new QGroupBox("Navigation");
        auto* navLayout = new QVBoxLayout(navGroup);

        auto* bookRow = new QHBoxLayout();
        bookRow->addWidget(new QLabel("Livre :"));
        m_bookCombo = new QComboBox();
        m_bookCombo->setMinimumWidth(160);
        connect(m_bookCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &SchilloPanel::onBookChanged);
        bookRow->addWidget(m_bookCombo, 1);
        navLayout->addLayout(bookRow);

        auto* chapRow = new QHBoxLayout();
        chapRow->addWidget(new QLabel("Chapitre :"));
        m_chapterCombo = new QComboBox();
        connect(m_chapterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &SchilloPanel::onChapterChanged);
        chapRow->addWidget(m_chapterCombo, 1);
        navLayout->addLayout(chapRow);

        navLayout->addWidget(new QLabel("Versets :"));
        m_verseList = new QListWidget();
        m_verseList->setMinimumHeight(200);
        connect(m_verseList, &QListWidget::itemClicked,
                this, &SchilloPanel::onVerseSelected);
        connect(m_verseList, &QListWidget::itemDoubleClicked,
                this, [this](QListWidgetItem* item) {
                    onVerseSelected(item);
                    onSendToScreen();
                });
        navLayout->addWidget(m_verseList);

        leftLayout->addWidget(navGroup);

        // History
        auto* histGroup = new QGroupBox("Historique");
        auto* histLayout = new QVBoxLayout(histGroup);
        m_historyList = new QListWidget();
        m_historyList->setMaximumHeight(120);
        connect(m_historyList, &QListWidget::itemClicked,
                this, &SchilloPanel::onHistorySelected);
        histLayout->addWidget(m_historyList);
        leftLayout->addWidget(histGroup);

        leftLayout->addStretch();
        splitter->addWidget(leftPanel);

        // Center panel: Search + Preview
        auto* centerPanel = new QWidget();
        auto* centerLayout = new QVBoxLayout(centerPanel);
        centerLayout->setContentsMargins(12, 12, 12, 12);
        centerLayout->setSpacing(8);

        // Search
        auto* searchGroup = new QGroupBox("Recherche");
        auto* searchLayout = new QVBoxLayout(searchGroup);
        auto* searchRow = new QHBoxLayout();
        m_searchEdit = new QLineEdit();
        m_searchEdit->setPlaceholderText("Rechercher un mot ou un verset...");
        connect(m_searchEdit, &QLineEdit::returnPressed, this, &SchilloPanel::onSearch);
        searchRow->addWidget(m_searchEdit);
        auto* btnSearch = new QPushButton("🔍");
        connect(btnSearch, &QPushButton::clicked, this, &SchilloPanel::onSearch);
        searchRow->addWidget(btnSearch);
        searchLayout->addLayout(searchRow);
        m_searchResults = new QListWidget();
        m_searchResults->setMaximumHeight(180);
        connect(m_searchResults, &QListWidget::itemClicked,
                this, &SchilloPanel::onSearchResultSelected);
        searchLayout->addWidget(m_searchResults);
        centerLayout->addWidget(searchGroup);

        // Preview
        auto* previewGroup = new QGroupBox("Aperçu du verset sélectionné");
        auto* previewLayout = new QVBoxLayout(previewGroup);
        m_versePreview = new QTextEdit();
        m_versePreview->setReadOnly(true);
        m_versePreview->setMinimumHeight(120);
        m_versePreview->setPlaceholderText("Sélectionnez un verset pour voir l'aperçu...");
        previewLayout->addWidget(m_versePreview);
        centerLayout->addWidget(previewGroup);

        // Action buttons
        auto* btnLayout = new QHBoxLayout();
        auto* btnSend = new QPushButton("📡  Envoyer à l'écran");
        btnSend->setObjectName("btnPrimary");
        btnSend->setMinimumHeight(42);
        connect(btnSend, &QPushButton::clicked, this, &SchilloPanel::onSendToScreen);
        btnLayout->addWidget(btnSend);

        auto* btnClear = new QPushButton("✕  Effacer l'écran");
        btnClear->setObjectName("btnDanger");
        btnClear->setMinimumHeight(42);
        connect(btnClear, &QPushButton::clicked, this, &SchilloPanel::onClearScreen);
        btnLayout->addWidget(btnClear);
        centerLayout->addLayout(btnLayout);

        centerLayout->addStretch();
        splitter->addWidget(centerPanel);

        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 2);

        mainLayout->addWidget(splitter, 1);

        // Status bar
        m_statusLabel = new QLabel();
        m_statusLabel->setObjectName("statusBar");
        m_statusLabel->setContentsMargins(12, 4, 12, 4);
        mainLayout->addWidget(m_statusLabel);
    }

    void populateVersions() {
        m_versionCombo->clear();
        for (auto& v : BibleManager::instance().getVersions()) {
            m_versionCombo->addItem(
                QString::fromStdString(v.name + " (" + v.language + ")"),
                QString::fromStdString(v.id)
            );
        }
    }

    void populateBooks() {
        m_bookCombo->clear();
        for (auto& book : BibleManager::instance().getBooks()) {
            m_bookCombo->addItem(QString::fromStdString(book));
        }
        populateChapters();
    }

    void populateChapters() {
        m_chapterCombo->clear();
        std::string book = m_bookCombo->currentText().toStdString();
        int count = BibleManager::instance().getChapterCount(book);
        for (int i = 1; i <= count; i++) {
            m_chapterCombo->addItem(QString::number(i), i);
        }
        populateVerses();
    }

    void populateVerses() {
        m_verseList->clear();
        std::string book = m_bookCombo->currentText().toStdString();
        int chapter = m_chapterCombo->currentData().toInt();
        auto verses = BibleManager::instance().getChapter(book, chapter);
        for (auto& v : verses) {
            QString text = QString("%1  %2")
                .arg(v.verse)
                .arg(QString::fromStdString(v.text.substr(0, 70)));
            if (v.text.size() > 70) text += "...";
            auto* item = new QListWidgetItem(text);
            item->setData(Qt::UserRole, v.verse);
            m_verseList->addItem(item);
        }
    }

    void refreshHistory() {
        m_historyList->clear();
        auto history = BibleManager::instance().getHistory();
        for (int i = (int)history.size() - 1; i >= 0; i--) {
            auto& v = history[i];
            auto* item = new QListWidgetItem(QString::fromStdString(v.reference));
            item->setData(Qt::UserRole, QVariant::fromValue(v));
            m_historyList->addItem(item);
        }
    }

    QString buildStyleSheet() {
        return R"(
            QDialog {
                background: #0f1117;
                color: #e8e8e8;
                font-family: "Segoe UI", "Helvetica Neue", sans-serif;
            }
            #toolbar {
                background: #1a1d27;
                border-bottom: 1px solid #2a2d3e;
            }
            #logo {
                font-size: 18px;
                color: #d4a843;
                letter-spacing: 3px;
            }
            #leftPanel {
                background: #12151f;
                border-right: 1px solid #1e2130;
            }
            QGroupBox {
                border: 1px solid #2a2d3e;
                border-radius: 6px;
                margin-top: 10px;
                padding-top: 6px;
                font-weight: bold;
                color: #9a9db8;
                font-size: 11px;
                text-transform: uppercase;
                letter-spacing: 1px;
            }
            QGroupBox::title { subcontrol-origin: margin; left: 10px; }
            QComboBox, QLineEdit {
                background: #1e2130;
                border: 1px solid #2e3148;
                border-radius: 4px;
                padding: 5px 8px;
                color: #e0e0e0;
            }
            QComboBox:focus, QLineEdit:focus {
                border-color: #d4a843;
            }
            QListWidget {
                background: #161822;
                border: 1px solid #2a2d3e;
                border-radius: 4px;
                color: #e0e0e0;
                outline: none;
            }
            QListWidget::item:selected {
                background: #2a2040;
                color: #d4a843;
            }
            QListWidget::item:hover {
                background: #1e2130;
            }
            QTextEdit {
                background: #161822;
                border: 1px solid #2a2d3e;
                border-radius: 4px;
                color: #e8e8e8;
                font-size: 14px;
                line-height: 1.6;
                padding: 8px;
            }
            #btnPrimary {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                    stop:0 #b8872a, stop:1 #d4a843);
                color: #0f1117;
                border: none;
                border-radius: 6px;
                font-weight: bold;
                font-size: 13px;
                padding: 8px 20px;
            }
            #btnPrimary:hover { background: #e0b850; }
            #btnPrimary:pressed { background: #a07020; }
            #btnDanger {
                background: #2a1a1a;
                color: #e05050;
                border: 1px solid #4a2020;
                border-radius: 6px;
                font-size: 13px;
                padding: 8px 20px;
            }
            #btnDanger:hover { background: #3a2020; border-color: #e05050; }
            #btnSecondary {
                background: #1e2130;
                color: #9ab0d0;
                border: 1px solid #2e3148;
                border-radius: 4px;
                padding: 5px 12px;
            }
            #btnSecondary:hover { border-color: #d4a843; color: #d4a843; }
            #statusBar {
                background: #0a0c14;
                color: #6a6d88;
                font-size: 11px;
                border-top: 1px solid #1e2130;
            }
            QPushButton {
                background: #1e2130;
                color: #9ab0d0;
                border: 1px solid #2e3148;
                border-radius: 4px;
                padding: 4px 10px;
            }
            QPushButton:hover { border-color: #d4a843; }
            QScrollBar:vertical {
                background: #12151f;
                width: 8px;
                border: none;
            }
            QScrollBar::handle:vertical {
                background: #2e3148;
                border-radius: 4px;
            }
            QLabel { color: #9a9db8; }
        )";
    }

    // Widgets
    QComboBox*   m_versionCombo = nullptr;
    QComboBox*   m_bookCombo    = nullptr;
    QComboBox*   m_chapterCombo = nullptr;
    QListWidget* m_verseList    = nullptr;
    QListWidget* m_historyList  = nullptr;
    QLineEdit*   m_searchEdit   = nullptr;
    QListWidget* m_searchResults= nullptr;
    QTextEdit*   m_versePreview = nullptr;
    QLabel*      m_statusLabel  = nullptr;

    Verse m_selectedVerse;
};

// ── Public entry point ───────────────────────────────────────────────────────
static SchilloPanel* g_panel = nullptr;

extern "C" void schillo_show_control_panel(void) {
    if (!g_panel) {
        QWidget* mainWindow = (QWidget*)obs_frontend_get_main_window();
        g_panel = new SchilloPanel(mainWindow);
    }
    g_panel->show();
    g_panel->raise();
    g_panel->activateWindow();
}

Q_DECLARE_METATYPE(Schillo::Verse)

#include "schillo-ui.moc"
