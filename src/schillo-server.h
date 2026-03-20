#pragma once
#include <string>
#include "schillo-bible.h"

namespace Schillo {

/* Lightweight HTTP server that serves the overlay HTML page
 * and provides a WebSocket/SSE endpoint for real-time verse push */
class OverlayServer {
public:
    static OverlayServer& instance();
    void start(int port, const std::string& overlayDir);
    void stop();
    void pushVerse(const Verse& v);
    void clearOverlay();
    int  port() const { return m_port; }

private:
    OverlayServer() = default;
    int         m_port = 9876;
    std::string m_overlayDir;
    bool        m_running = false;

    // Last pushed verse (for late-connecting clients)
    Verse       m_lastVerse;
    bool        m_hasVerse = false;
};

extern "C" void schillo_start_overlay_server(int port);

} // namespace Schillo
