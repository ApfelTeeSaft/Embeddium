#include "../Network/WebSocketServer.h"
#include "../Backend/AccountState.h"
#include "../Core/Log.h"
#include "../Utilities/UuidGenerator.h"

#include <string>
#include <string_view>
#include <memory>
#include <functional>
#include <algorithm>
#include <cctype>

// XMPP-over-WebSocket (RFC 7395) with SASL PLAIN and resource binding.
//
// Flow:
//   1. Client → <open/>                   (stream open)
//   2. Server → <open/> + SASL features
//   3. Client → <auth>b64</auth>
//   4. Server → <success/>
//   5. Client → <open/>                   (post-auth stream)
//   6. Server → <open/> + bind/session features
//   7. Client → <iq> bind / session
//   8. Server → <iq result> with bound JID
//   9. Client ↔ Server: roster, presence, pings, messages

namespace Embeddium::XmppServer {

namespace {

constexpr std::string_view kXmppDomain = "prod.ol.epicgames.com";

static bool Contains(std::string_view haystack, std::string_view needle) {
    if (needle.size() > haystack.size()) return false;
    auto it = std::search(haystack.begin(), haystack.end(),
                          needle.begin(), needle.end(),
                          [](char a, char b) {
                              return ::tolower((unsigned char)a) == ::tolower((unsigned char)b);
                          });
    return it != haystack.end();
}

static std::string AttrValue(std::string_view xml, std::string_view attr) {
    std::string search(attr); search += '=';
    auto pos = xml.find(search);
    if (pos == std::string_view::npos) return {};
    pos += search.size();
    if (pos >= xml.size()) return {};
    char quote = xml[pos];
    if (quote != '"' && quote != '\'') return {};
    ++pos;
    auto end = xml.find(quote, pos);
    if (end == std::string_view::npos) return {};
    return std::string(xml.substr(pos, end - pos));
}

static std::string InnerText(std::string_view xml) {
    auto start = xml.find('>');
    if (start == std::string_view::npos) return {};
    ++start;
    auto end = xml.rfind('<');
    if (end == std::string_view::npos || end < start) return {};
    return std::string(xml.substr(start, end - start));
}

struct XmppSession {
    WebSocketSession::Ptr ws;
    std::string accountId;
    std::string resource;
    std::string jid;
    enum class Phase { Open, Auth, Bound } phase = Phase::Open;

    explicit XmppSession(WebSocketSession::Ptr s) : ws(std::move(s)) {}

    void Send(std::string xml) { ws->SendText(std::move(xml)); }

    void SendOpen(bool withFeatures) {
        std::string sid = UuidGenerator::MakeIDNoDashes();
        Send("<open xmlns=\"urn:ietf:params:xml:ns:xmpp-framing\""
             " from=\"" + std::string(kXmppDomain) + "\""
             " id=\""   + sid + "\""
             " version=\"1.0\" xml:lang=\"en\"/>");
        if (withFeatures) {
            Send("<stream:features>"
                 "<mechanisms xmlns=\"urn:ietf:params:xml:ns:xmpp-sasl\">"
                 "<mechanism>PLAIN</mechanism>"
                 "</mechanisms>"
                 "</stream:features>");
        } else {
            Send("<stream:features>"
                 "<bind xmlns=\"urn:ietf:params:xml:ns:xmpp-bind\"/>"
                 "<session xmlns=\"urn:ietf:params:xml:ns:xmpp-session\"/>"
                 "</stream:features>");
        }
    }

    void SendSuccess() { Send("<success xmlns=\"urn:ietf:params:xml:ns:xmpp-sasl\"/>"); }

    void SendBindResult(const std::string& iqId) {
        Send("<iq xmlns=\"jabber:client\" type=\"result\" id=\"" + iqId + "\">"
             "<bind xmlns=\"urn:ietf:params:xml:ns:xmpp-bind\">"
             "<jid>" + jid + "</jid>"
             "</bind></iq>");
    }

    void SendSessionResult(const std::string& iqId) {
        Send("<iq xmlns=\"jabber:client\" type=\"result\""
             " to=\"" + jid + "\" id=\"" + iqId + "\"/>");
    }

    void SendRosterResult(const std::string& iqId) {
        Send("<iq xmlns=\"jabber:client\" type=\"result\""
             " to=\"" + jid + "\" id=\"" + iqId + "\">"
             "<query xmlns=\"jabber:iq:roster\"/></iq>");
    }

    void SendPresenceAck() {
        Send("<presence xmlns=\"jabber:client\""
             " to=\""   + jid + "\""
             " from=\"" + jid + "\" type=\"available\"/>");
    }

    void SendPingResult(const std::string& iqId, const std::string& from) {
        Send("<iq xmlns=\"jabber:client\" type=\"result\""
             " to=\"" + from + "\" id=\"" + iqId + "\"/>");
    }

    void OnMessage(const std::string& msg) {
        std::string_view xml(msg);
        while (!xml.empty() && std::isspace((unsigned char)xml.front())) xml.remove_prefix(1);
        if (xml.empty()) return;

        if (Contains(xml, "<open")) {
            if (phase == Phase::Open) {
                Log::Debug("XMPP: stream open (phase=Open)");
                SendOpen(true);
            } else if (phase == Phase::Auth) {
                Log::Debug("XMPP: stream open (phase=Auth, advancing to Bound)");
                SendOpen(false);
                phase = Phase::Bound;
            }
            return;
        }

        if (Contains(xml, "<auth")) {
            accountId = AccountState::Get();
            if (accountId.empty()) accountId = "embeddium";
            phase = Phase::Auth;
            Log::Debug("XMPP: auth, accountId=" + accountId);
            SendSuccess();
            return;
        }

        if (Contains(xml, "<iq")) {
            std::string iqId   = AttrValue(xml, "id");
            std::string from   = AttrValue(xml, "from");

            if (Contains(xml, "xmpp-bind") ||
                Contains(xml, "xmlns=\"urn:ietf:params:xml:ns:xmpp-bind\"")) {
                resource = InnerText(xml);
                if (resource.empty()) resource = UuidGenerator::MakeIDNoDashes();
                jid = accountId + "@" + std::string(kXmppDomain) + "/" + resource;
                Log::Debug("XMPP: bind, jid=" + jid);
                SendBindResult(iqId);
                return;
            }

            if (Contains(xml, "xmpp-session") ||
                Contains(xml, "xmlns=\"urn:ietf:params:xml:ns:xmpp-session\"")) {
                Log::Debug("XMPP: session established");
                SendSessionResult(iqId);
                return;
            }

            if (Contains(xml, "jabber:iq:roster")) {
                SendRosterResult(iqId);
                return;
            }

            if (Contains(xml, "urn:ietf:params:xml:ns:xmpp-ping") ||
                Contains(xml, "jabber:client\" type=\"get\"")) {
                SendPingResult(iqId, from.empty() ? jid : from);
                return;
            }

            if (!iqId.empty())
                Send("<iq xmlns=\"jabber:client\" type=\"result\" id=\"" + iqId + "\"/>");
            return;
        }

        if (Contains(xml, "<presence")) {
            SendPresenceAck();
            return;
        }
    }
};

}

void OnSession(WebSocketSession::Ptr session) {
    Log::Debug("XMPP: session #" + std::to_string(session->Id()) + " connected");
    auto state = std::make_shared<XmppSession>(session);

    session->SetMessageHandler([state](std::string_view msg) {
        state->OnMessage(std::string(msg));
    });

    session->SetCloseHandler([state]() { (void)state; });
}

} // namespace Embeddium::XmppServer
