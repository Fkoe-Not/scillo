#include "schillo-server.h"
#include <obs-module.h>
#include <QTcpServer>
#include <QTcpSocket>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QJsonObject>
#include <QJsonDocument>
#include <QThread>
#include <QTimer>
#include <vector>
#include <mutex>

namespace Schillo {

// ── SSE client list ──────────────────────────────────────────────────────────
static std::vector<QTcpSocket*> g_sseClients;
static std::mutex g_sseMutex;

// ── Qt HTTP server (runs in its own thread) ──────────────────────────────────
class SchilloHttpServer : public QObject {
    Q_OBJECT
public:
    explicit SchilloHttpServer(int port, const QString& overlayDir, QObject* parent = nullptr)
        : QObject(parent), m_port(port), m_overlayDir(overlayDir) {}

    void start() {
        m_server = new QTcpServer(this);
        connect(m_server, &QTcpServer::newConnection, this, &SchilloHttpServer::onNewConnection);
        if (!m_server->listen(QHostAddress::LocalHost, m_port)) {
            blog(LOG_WARNING, "[Schillo] HTTP server failed to start on port %d", m_port);
        } else {
            blog(LOG_INFO, "[Schillo] Overlay server listening on http://127.0.0.1:%d", m_port);
        }
    }

    void pushVerseToClients(const QString& json) {
        std::lock_guard<std::mutex> lock(g_sseMutex);
        QByteArray data = ("data: " + json + "\n\n").toUtf8();
        for (auto* socket : g_sseClients) {
            if (socket->isOpen()) socket->write(data);
        }
    }

    void clearClients() {
        std::lock_guard<std::mutex> lock(g_sseMutex);
        QByteArray data = "data: {\"action\":\"clear\"}\n\n";
        for (auto* socket : g_sseClients) {
            if (socket->isOpen()) socket->write(data);
        }
    }

private slots:
    void onNewConnection() {
        while (m_server->hasPendingConnections()) {
            QTcpSocket* socket = m_server->nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
                handleRequest(socket);
            });
            connect(socket, &QTcpSocket::disconnected, this, [socket]() {
                std::lock_guard<std::mutex> lock(g_sseMutex);
                g_sseClients.erase(
                    std::remove(g_sseClients.begin(), g_sseClients.end(), socket),
                    g_sseClients.end()
                );
                socket->deleteLater();
            });
        }
    }

    void handleRequest(QTcpSocket* socket) {
        QByteArray request = socket->readAll();
        QString req = QString::fromUtf8(request);
        QString method = req.section(' ', 0, 0);
        QString path   = req.section(' ', 1, 1);

        if (path == "/events") {
            // SSE endpoint
            QByteArray header =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/event-stream\r\n"
                "Cache-Control: no-cache\r\n"
                "Connection: keep-alive\r\n"
                "Access-Control-Allow-Origin: *\r\n"
                "\r\n";
            socket->write(header);
            std::lock_guard<std::mutex> lock(g_sseMutex);
            g_sseClients.push_back(socket);
        } else {
            // Static file serving
            QString filePath;
            if (path == "/" || path.isEmpty()) {
                filePath = m_overlayDir + "/index.html";
            } else {
                filePath = m_overlayDir + path;
            }

            QFile file(filePath);
            if (!file.exists()) {
                QByteArray resp = "HTTP/1.1 404 Not Found\r\n\r\nNot Found";
                socket->write(resp);
                socket->disconnectFromHost();
                return;
            }

            QMimeDatabase db;
            QMimeType mime = db.mimeTypeForFile(filePath);

            file.open(QIODevice::ReadOnly);
            QByteArray content = file.readAll();

            QByteArray header = "HTTP/1.1 200 OK\r\n"
                "Content-Type: " + mime.name().toUtf8() + "\r\n"
                "Content-Length: " + QByteArray::number(content.size()) + "\r\n"
                "Connection: close\r\n\r\n";

            socket->write(header + content);
            socket->disconnectFromHost();
        }
    }

private:
    QTcpServer* m_server = nullptr;
    int         m_port;
    QString     m_overlayDir;
};

// ── Global server instance ────────────────────────────────────────────────────
static SchilloHttpServer* g_httpServer = nullptr;
static QThread*           g_serverThread = nullptr;

OverlayServer& OverlayServer::instance() {
    static OverlayServer inst;
    return inst;
}

void OverlayServer::start(int port, const std::string& overlayDir) {
    m_port = port;
    m_overlayDir = overlayDir;
    m_running = true;

    g_serverThread = new QThread();
    g_httpServer = new SchilloHttpServer(port, QString::fromStdString(overlayDir));
    g_httpServer->moveToThread(g_serverThread);
    QObject::connect(g_serverThread, &QThread::started, g_httpServer, &SchilloHttpServer::start);
    g_serverThread->start();
}

void OverlayServer::pushVerse(const Verse& v) {
    if (!g_httpServer) return;
    m_lastVerse = v;
    m_hasVerse = true;

    QJsonObject obj;
    obj["action"]    = "show";
    obj["reference"] = QString::fromStdString(v.reference);
    obj["book"]      = QString::fromStdString(v.book);
    obj["chapter"]   = v.chapter;
    obj["verse"]     = v.verse;
    obj["text"]      = QString::fromStdString(v.text);

    QString json = QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
    QMetaObject::invokeMethod(g_httpServer, [json]() {
        g_httpServer->pushVerseToClients(json);
    }, Qt::QueuedConnection);
}

void OverlayServer::clearOverlay() {
    if (!g_httpServer) return;
    m_hasVerse = false;
    QMetaObject::invokeMethod(g_httpServer, []() {
        g_httpServer->clearClients();
    }, Qt::QueuedConnection);
}

void OverlayServer::stop() {
    if (g_serverThread) {
        g_serverThread->quit();
        g_serverThread->wait();
    }
    m_running = false;
}

extern "C" void schillo_start_overlay_server(int port) {
    const char* dataPath = obs_get_module_data_path(obs_current_module());
    std::string overlayDir = std::string(dataPath) + "/overlay";
    OverlayServer::instance().start(port, overlayDir);
}

} // namespace Schillo

#include "schillo-server.moc"
