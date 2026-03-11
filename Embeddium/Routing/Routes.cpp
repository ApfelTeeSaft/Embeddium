#include "Routes.h"
#include "McpRoutes.h"
#include "../HTTP/HttpRequest.h"
#include "../HTTP/HttpResponse.h"
#include "../Assets/AssetManager.h"
#include "../Backend/AccountState.h"
#include "../Backend/FriendStore.h"
#include "../Backend/PrivacyStore.h"
#include "../Backend/ProfileStore.h"
#include "../Backend/ItemShopService.h"
#include "../Backend/TimelineService.h"
#include "../Backend/ContentService.h"
#include "../Backend/CloudStorageService.h"
#include "../Backend/TheaterService.h"
#include "../Backend/VersionService.h"
#include "../Core/Config.h"
#include "../Utilities/JsonUtils.h"
#include "../Utilities/UuidGenerator.h"
#include "../Utilities/StringUtils.h"

#include <chrono>
#include <sstream>
#include <iomanip>
#include <string>

namespace Embeddium::Routes {

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

static std::string NowIso() {
    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    gmtime_s(&tm, &t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S.000Z");
    return ss.str();
}

static VersionInfo GetVer(const HttpRequest& req) {
    return VersionService::Parse(req.Header("User-Agent"));
}

// ─────────────────────────────────────────────────────────────────────────────
// RegisterAll — registers every HTTP route
// ─────────────────────────────────────────────────────────────────────────────
void RegisterAll(Router& router) {


    router.Get("/fortnite/api/version", [](HttpRequest&) {
        return HttpResponse().Json({
            {"app","fortnite"},{"serverDate",NowIso()},
            {"overridePropertiesVersion","unknown"},{"cln","17951730"},
            {"build","444"},{"moduleName","Fortnite-Core"},
            {"buildDate","2021-10-27T21:00:51.697Z"},
            {"version","18.30"},{"branch","Release-18.30"},
            {"modules",{
                {"Epic-LightSwitch-AccessControlCore",{
                    {"cln","17237679"},{"build","b2130"},
                    {"buildDate","2021-08-19T18:56:08.144Z"},
                    {"version","1.0.0"},{"branch","trunk"}}},
                {"epic-xmpp-api-v1-base",{
                    {"cln","5131a23c1470acbd9c94fae695ef7d899c1a41d6"},
                    {"build","b3595"},{"buildDate","2019-07-30T09:11:06.587Z"},
                    {"version","0.0.1"},{"branch","master"}}},
                {"epic-common-core",{
                    {"cln","17909521"},{"build","3217"},
                    {"buildDate","2021-10-25T18:41:12.486Z"},
                    {"version","3.0"},{"branch","TRUNK"}}}
            }}
        });
    });

    router.Get("/fortnite/api/v2/versioncheck/*", [](HttpRequest&) {
        return HttpResponse().Json({{"type","NO_UPDATE"}});
    });
    router.Get("/fortnite/api/v2/versioncheck*", [](HttpRequest&) {
        return HttpResponse().Json({{"type","NO_UPDATE"}});
    });
    router.Get("/fortnite/api/versioncheck*", [](HttpRequest&) {
        return HttpResponse().Json({{"type","NO_UPDATE"}});
    });

    router.Get("/lightswitch/api/service/Fortnite/status", [](HttpRequest&) {
        return HttpResponse().Json({
            {"serviceInstanceId","fortnite"},{"status","UP"},
            {"message","Fortnite is online"},{"maintenanceUri",nullptr},
            {"overrideCatalogIds",Json::array({"a7f138b2e51945ffbfdacc1af0541053"})},
            {"allowedActions",Json::array()},{"banned",false},
            {"launcherInfoDTO",{
                {"appName","Fortnite"},
                {"catalogItemId","4fe75bbc5a674f4f9b356b5c90567da5"},
                {"namespace","fn"}}}
        });
    });

    router.Get("/lightswitch/api/service/bulk/status", [](HttpRequest&) {
        return HttpResponse().Json(Json::array({{
            {"serviceInstanceId","fortnite"},{"status","UP"},
            {"message","fortnite is up."},{"maintenanceUri",nullptr},
            {"overrideCatalogIds",Json::array({"a7f138b2e51945ffbfdacc1af0541053"})},
            {"allowedActions",Json::array({"PLAY","DOWNLOAD"})},
            {"banned",false},
            {"launcherInfoDTO",{
                {"appName","Fortnite"},
                {"catalogItemId","4fe75bbc5a674f4f9b356b5c90567da5"},
                {"namespace","fn"}}}
        }}));
    });


    router.Get("/account/api/public/account", [](HttpRequest& req) {
        Json arr = Json::array();
        std::string id = req.Query("accountId");
        if (!id.empty()) {
            auto at = id.find('@');
            if (at != std::string::npos) id = id.substr(0, at);
            arr.push_back({{"id",id},{"displayName",id},{"externalAuths",Json::object()}});
        }
        return HttpResponse().Json(arr);
    });

    router.Get("/account/api/public/account/:accountId", [](HttpRequest& req) {
        std::string accountId = req.Param("accountId");
        auto at = accountId.find('@');
        if (at != std::string::npos) accountId = accountId.substr(0, at);
        AccountState::SetFromLogin(accountId);
        std::string name = AccountState::Get();
        return HttpResponse().Json({
            {"id",req.Param("accountId")},{"displayName",name},{"name","Embeddium"},
            {"email",name+"@embeddium.com"},{"failedLoginAttempts",0},
            {"lastLogin",NowIso()},{"numberOfDisplayNameChanges",0},
            {"ageGroup","UNKNOWN"},{"headless",false},{"country","US"},
            {"lastName","Embeddium"},{"preferredLanguage","en"},
            {"canUpdateDisplayName",false},{"tfaEnabled",false},
            {"emailVerified",true},{"minorVerified",false},{"minorExpected",false},
            {"minorStatus","NOT_MINOR"},{"cabinedMode",false},{"hasHashedEmail",false}
        });
    });

    router.Post("/account/api/oauth/token", [](HttpRequest& req) {
        std::string username;
        auto body = req.BodyJson();
        if (body.is_object()) username = body.value("username","");
        if (username.empty()) username = req.Query("username");
        if (!username.empty()) AccountState::SetFromLogin(username);
        std::string name = AccountState::Get();
        return HttpResponse().Json({
            {"access_token","embeddiumtokenlol"},{"expires_in",28800},
            {"expires_at","9999-12-02T01:12:01.100Z"},{"token_type","bearer"},
            {"refresh_token","embeddiumtokenlol"},{"refresh_expires",86400},
            {"refresh_expires_at","9999-12-02T01:12:01.100Z"},
            {"account_id",name},{"client_id","embeddiumclientidlol"},
            {"internal_client",true},{"client_service","fortnite"},
            {"displayName",name},{"app","fortnite"},{"in_app_id",name},
            {"device_id","embeddiumdeviceidlol"}
        });
    });

    router.Post("/auth/v1/oauth/token", [](HttpRequest&) {
        std::string name = AccountState::Get();
        return HttpResponse().Json({
            {"access_token","embeddiumtokenlol"},{"token_type","bearer"},
            {"expires_in",28800},{"expires_at","9999-12-31T23:59:59.999Z"},
            {"nonce","embeddiumserver"},
            {"features",Json::array({"AntiCheat","CommerceService","Connect",
                "ContentService","Ecom","EpicConnect","Inventories","LockerService",
                "MagpieService","Matchmaking Service","PCBService","QuestService","Stats"})},
            {"deployment_id","embeddiumdeploymentidlol"},
            {"organization_id","embeddiumorganizationidlol"},
            {"organization_user_id","embeddiumorganisationuseridlol"},
            {"product_id","prod-fn"},{"product_user_id","embeddiumproductuseridlol"},
            {"product_user_id_created",false},
            {"id_token","embeddiumidtokenlol"},{"sandbox_id","fn"}
        });
    });

    router.Post("/epic/oauth/v2/token", [](HttpRequest&) {
        std::string name = AccountState::Get();
        return HttpResponse().Json({
            {"scope","basic_profile friends_list openid presence"},
            {"token_type","bearer"},{"access_token","embeddiumtokenlol"},
            {"expires_in",28800},{"expires_at","9999-12-31T23:59:59.999Z"},
            {"refresh_token","embeddiumtokenlol"},{"refresh_expires_in",86400},
            {"refresh_expires_at","9999-12-31T23:59:59.999Z"},
            {"account_id",name},{"client_id","embeddiumclientidlol"},
            {"application_id","embeddiumapplicationidlol"},
            {"selected_account_id",name},{"id_token","embeddiumtokenlol"}
        });
    });

    router.Get("/account/api/oauth/verify", [](HttpRequest&) {
        std::string name = AccountState::Get();
        return HttpResponse().Json({
            {"token","embeddiumtokenlol"},
            {"session_id","3c3662bcb661d6de679c636744c66b62"},
            {"token_type","bearer"},{"client_id","embeddiumclientidlol"},
            {"internal_client",true},{"client_service","fortnite"},
            {"account_id",name},{"expires_in",28800},
            {"expires_at","9999-12-02T01:12:01.100Z"},
            {"auth_method","exchange_code"},{"display_name",name},
            {"app","fortnite"},{"in_app_id",name},
            {"device_id","embeddiumdeviceidlol"}
        });
    });

    router.Post("/account/api/oauth/exchange", [](HttpRequest&) {
        return HttpResponse().Json(Json::object());
    });

    router.Delete("/account/api/oauth/sessions/kill", [](HttpRequest&) {
        return HttpResponse().NoContent();
    });
    router.Delete("/account/api/oauth/sessions/kill/*", [](HttpRequest&) {
        return HttpResponse().NoContent();
    });

    router.Get("/account/api/epicdomains/ssodomains", [](HttpRequest&) {
        return HttpResponse().Json(Json::array(
            {"unrealengine.com","unrealtournament.com","fortnite.com","epicgames.com"}));
    });

    router.Get("/account/api/public/account/*/externalAuths", [](HttpRequest&) {
        return HttpResponse().Json(Json::array());
    });

    router.Post("/fortnite/api/game/v2/tryPlayOnPlatform/account/*", [](HttpRequest&) {
        return HttpResponse().Text("true");
    });

    router.Get("/sdk/v1/*", [](HttpRequest&) {
        return HttpResponse().Json(JsonUtils::ParseSafe(AssetManager::GetJSON("sdkv1.json")));
    });

    router.Get("/epic/id/v2/sdk/accounts", [](HttpRequest&) {
        std::string name = AccountState::Get();
        return HttpResponse().Json(Json::array({{
            {"accountId",name},{"displayName",name},
            {"preferredLanguage","en"},{"cabinedMode",false},{"empty",false}
        }}));
    });


    router.Get("/affiliate/api/public/affiliates/slug/:slug", [](HttpRequest& req) {
        std::string slug = req.Param("slug");
        Json sac = JsonUtils::ParseSafe(AssetManager::GetJSON("SAC.json"));
        if (sac.is_array()) {
            for (const auto& code : sac) {
                if (!code.is_string()) continue;
                std::string c = code.get<std::string>();
                if (StringUtils::IEquals(slug, c))
                    return HttpResponse().Json({
                        {"id",c},{"slug",c},{"displayName",c},
                        {"status","ACTIVE"},{"verified",false}
                    });
            }
        }
        return HttpResponse().Status(404).Json(Json::object());
    });


    router.Get("/friends/api/v1/*/settings", [](HttpRequest&) {
        return HttpResponse().Json(Json::object());
    });
    router.Get("/friends/api/v1/*/blocklist", [](HttpRequest&) {
        return HttpResponse().Json(Json::array());
    });
    router.Get("/friends/api/public/blocklist/*", [](HttpRequest&) {
        return HttpResponse().Json({{"blockedUsers",Json::array()}});
    });
    router.Get("/friends/api/public/list/fortnite/*/recentPlayers", [](HttpRequest&) {
        return HttpResponse().Json(Json::array());
    });

    router.Get("/friends/api/public/friends/:accountId", [](HttpRequest& req) {
        std::string id = req.Param("accountId");
        Json list = FriendStore::GetFriendList(id);
        if (GetVer(req).season >= 7) {
            Json filtered = Json::array();
            for (const auto& f : list)
                if (f.value("accountId","") != id) filtered.push_back(f);
            return HttpResponse().Json(filtered);
        }
        return HttpResponse().Json(list);
    });

    router.Get("/friends/api/v1/:accountId/summary", [](HttpRequest& req) {
        return HttpResponse().Json(FriendStore::GetFriendSummary(req.Param("accountId")));
    });


    router.Get("/fortnite/api/game/v2/privacy/account/:accountId", [](HttpRequest& req) {
        return HttpResponse().Json(PrivacyStore::Get(req.Param("accountId")));
    });

    router.Post("/fortnite/api/game/v2/privacy/account/:accountId", [](HttpRequest& req) {
        auto body = req.BodyJson();
        bool optOut = body.is_object() ? body.value("optOutOfPublicLeaderboards",false) : false;
        return HttpResponse().Json(PrivacyStore::SetOptOut(req.Param("accountId"), optOut));
    });


    router.Get("/fortnite/api/calendar/v1/timeline", [](HttpRequest& req) {
        Config cfg = ConfigLoader::LoadEmbedded();
        return HttpResponse().Json(TimelineService::BuildTimeline(GetVer(req), cfg));
    });


    router.Get("/fortnite/api/storefront/v2/catalog", [](HttpRequest& req) {
        if (req.Header("User-Agent").find("2870186") != std::string::npos)
            return HttpResponse().Status(404).NoContent();

        auto ver = GetVer(req);
        Json catalog = JsonUtils::DeepCopy(ItemShopService::GetCatalog());

        if (ver.build >= 30.10f) {
            std::string s = catalog.dump();
            s = StringUtils::ReplaceAll(s,"\"Normal\"","\"Size_1_x_2\"");
            catalog = JsonUtils::ParseSafe(s);
        }
        if (ver.build >= 30.20f) {
            std::string s = catalog.dump();
            s = StringUtils::ReplaceAll(s,"Game/Items/CardPacks/","SaveTheWorld/Items/CardPacks/");
            catalog = JsonUtils::ParseSafe(s);
        }
        return HttpResponse().Json(catalog);
    });

    router.Get("/fortnite/api/storefront/v2/keychain", [](HttpRequest&) {
        return HttpResponse().Json(JsonUtils::ParseSafe(AssetManager::GetJSON("keychain.json")));
    });

    router.Get("/catalog/api/shared/bulk/offers", [](HttpRequest&) {
        return HttpResponse().Json(Json::object());
    });


    router.Get("/content/api/pages/fortnite-game", [](HttpRequest& req) {
        return HttpResponse().Json(ContentService::Build(GetVer(req), req.Header("Accept-Language")));
    });


    router.Get("/fortnite/api/cloudstorage/system", [](HttpRequest& req) {
        auto ver = GetVer(req);
        if (ver.build >= 9.40f && ver.build <= 10.40f)
            return HttpResponse().Status(404).NoContent();
        return HttpResponse().Json(CloudStorageService::GetSystemFiles(ver));
    });

    router.Get("/fortnite/api/cloudstorage/system/:file", [](HttpRequest& req) {
        auto ver = GetVer(req);
        std::string content = CloudStorageService::GetSystemFile(req.Param("file"), ver);
        if (content.empty()) return HttpResponse().Status(200).NoContent();
        return HttpResponse().Status(200).Text(content).ContentType("application/octet-stream");
    });

    router.Get("/fortnite/api/cloudstorage/user/*/:file", [](HttpRequest& req) {
        if (!StringUtils::IEquals(req.Param("file"), "clientsettings.sav"))
            return HttpResponse().Status(404).Json({{"error","file not found"}});
        auto ver = GetVer(req);
        if (!CloudStorageService::HasClientSettings(ver.CL))
            return HttpResponse().Status(200).NoContent();
        std::string data = CloudStorageService::ReadClientSettings(ver.CL);
        return HttpResponse().Status(200).Binary(data).ContentType("application/octet-stream");
    });

    router.Get("/fortnite/api/cloudstorage/user/:accountId", [](HttpRequest& req) {
        auto ver = GetVer(req);
        return HttpResponse().Json(CloudStorageService::GetUserFileList(req.Param("accountId"), ver.CL));
    });

    router.Put("/fortnite/api/cloudstorage/user/*/:file", [](HttpRequest& req) {
        if (!StringUtils::IEquals(req.Param("file"), "clientsettings.sav"))
            return HttpResponse().Status(404).Json({{"error","file not found"}});
        auto ver = GetVer(req);
        CloudStorageService::WriteClientSettings(ver.CL, req.Body());
        return HttpResponse().Status(204).NoContent();
    });


    router.Post("*/api/v2/discovery/surface/*", [](HttpRequest&) {
        auto j = JsonUtils::ParseSafe(AssetManager::GetJSON("Athena/Discovery/discovery_frontend.json"));
        return HttpResponse().Json(j.value("v2", Json::object()));
    });

    router.Post("*/discovery/surface/*", [](HttpRequest&) {
        auto j = JsonUtils::ParseSafe(AssetManager::GetJSON("Athena/Discovery/discovery_frontend.json"));
        return HttpResponse().Json(j.value("v1", Json::object()));
    });

    router.Get("/fortnite/api/discovery/accessToken/:branch", [](HttpRequest& req) {
        return HttpResponse().Json({
            {"branchName",req.Param("branch")},{"appId","Fortnite"},
            {"token","embeddiumtokenlol"}
        });
    });

    router.Post("/links/api/fn/mnemonic", [](HttpRequest&) {
        auto disc = JsonUtils::ParseSafe(AssetManager::GetJSON("Athena/Discovery/discovery_frontend.json"));
        Json arr = Json::array();
        try {
            for (const auto& r : disc["v2"]["Panels"][1]["Pages"][0]["results"])
                arr.push_back(r["linkData"]);
        } catch (...) {}
        return HttpResponse().Json(arr);
    });

    router.Get("/links/api/fn/mnemonic/:playlist/related", [](HttpRequest& req) {
        auto disc = JsonUtils::ParseSafe(AssetManager::GetJSON("Athena/Discovery/discovery_frontend.json"));
        Json resp = {{"parentLinks",Json::array()},{"links",Json::object()}};
        std::string pl = req.Param("playlist");
        try {
            for (const auto& r : disc["v2"]["Panels"][1]["Pages"][0]["results"]) {
                const auto& ld = r["linkData"];
                if (ld.value("mnemonic","") == pl) resp["links"][pl] = ld;
            }
        } catch (...) {}
        return HttpResponse().Json(resp);
    });

    router.Get("/links/api/fn/mnemonic/*", [](HttpRequest& req) {
        auto disc = JsonUtils::ParseSafe(AssetManager::GetJSON("Athena/Discovery/discovery_frontend.json"));
        std::string path(req.Path());
        auto slash = path.rfind('/');
        std::string mn = slash != std::string::npos ? path.substr(slash+1) : path;
        try {
            for (const auto& r : disc["v2"]["Panels"][1]["Pages"][0]["results"])
                if (r["linkData"].value("mnemonic","") == mn)
                    return HttpResponse().Json(r["linkData"]);
        } catch (...) {}
        return HttpResponse().Json(Json::object());
    });

    router.Post("/api/v1/links/lock-status/:accountId/check", [](HttpRequest&) {
        return HttpResponse().Json({{"results",Json::array()},{"hasMore",false}});
    });


    router.Get("/fortnite/api/matchmaking/session/findPlayer/*", [](HttpRequest&) {
        return HttpResponse().Status(200).NoContent();
    });

    router.Get("/fortnite/api/game/v2/matchmakingservice/ticket/player/*", [](HttpRequest& req) {
        std::string bucketId = req.Query("bucketId");
        std::string buildId;
        auto colon = bucketId.find(':');
        if (colon != std::string::npos) buildId = bucketId.substr(0, colon);

        HttpResponse resp;
        resp.SetCookie("currentbuildUniqueId", buildId, "/");
        resp.Json({
            {"serviceUrl","ws://127.0.0.1"},{"ticketType","mms-player"},
            {"payload","69="},{"signature","420="}
        });
        return resp;
    });

    router.Get("/fortnite/api/game/v2/matchmaking/account/:accountId/session/:sessionId",
               [](HttpRequest& req) {
        return HttpResponse().Json({
            {"accountId",req.Param("accountId")},
            {"sessionId",req.Param("sessionId")},
            {"key","AOJEv8uTFmUh7XM2328kq9rlAzeQ5xzWzPIiyKn2s7s="}
        });
    });

    router.Get("/fortnite/api/matchmaking/session/:session_id", [](HttpRequest& req) {
        Config cfg = ConfigLoader::LoadEmbedded();
        return HttpResponse().Json({
            {"id",req.Param("session_id")},
            {"ownerId",StringUtils::ToUpper(UuidGenerator::MakeIDNoDashes())},
            {"ownerName","[DS]fortnite-liveeugcec1c2e30ubrcore0a-z8hj-1968"},
            {"serverName","[DS]fortnite-liveeugcec1c2e30ubrcore0a-z8hj-1968"},
            {"serverAddress",cfg.gameServerIp},{"serverPort",cfg.gameServerPort},
            {"maxPublicPlayers",220},{"openPublicPlayers",175},
            {"maxPrivatePlayers",0},{"openPrivatePlayers",0},
            {"attributes",{
                {"REGION_s","EU"},{"GAMEMODE_s","FORTATHENA"},
                {"ALLOWBROADCASTING_b",true},{"SUBREGION_s","GB"},
                {"DCID_s","FORTNITE-LIVEEUGCEC1C2E30UBRCORE0A-14840880"},
                {"tenant_s","Fortnite"},{"MATCHMAKINGPOOL_s","Any"},
                {"STORMSHIELDDEFENSETYPE_i",0},{"HOTFIXVERSION_i",0},
                {"PLAYLISTNAME_s","Playlist_DefaultSolo"},
                {"SESSIONKEY_s",StringUtils::ToUpper(UuidGenerator::MakeIDNoDashes())},
                {"TENANT_s","Fortnite"},{"BEACONPORT_i",15009}
            }},
            {"publicPlayers",Json::array()},{"privatePlayers",Json::array()},
            {"totalPlayers",45},{"allowJoinInProgress",false},
            {"shouldAdvertise",false},{"isDedicated",false},
            {"usesStats",false},{"allowInvites",false},{"usesPresence",false},
            {"allowJoinViaPresence",true},{"allowJoinViaPresenceFriendsOnly",false},
            {"buildUniqueId", req.Cookie("currentbuildUniqueId").empty()
                              ? std::string("0") : req.Cookie("currentbuildUniqueId")},
            {"lastUpdated",NowIso()},{"started",false}
        });
    });

    router.Post("/fortnite/api/matchmaking/session/*/join", [](HttpRequest&) {
        return HttpResponse().Status(204).NoContent();
    });

    router.Post("/fortnite/api/matchmaking/session/matchMakingRequest", [](HttpRequest&) {
        return HttpResponse().Json(Json::array());
    });


    router.Get("/party/api/v1/Fortnite/user/*", [](HttpRequest&) {
        return HttpResponse().Json({
            {"current",Json::array()},{"pending",Json::array()},
            {"invites",Json::array()},{"pings",Json::array()}
        });
    });

    router.Post("/party/api/v1/Fortnite/parties", [](HttpRequest& req) {
        auto body = req.BodyJson();
        if (!body.is_object() || !body.contains("join_info") ||
            !body["join_info"].contains("connection"))
            return HttpResponse().Json(Json::object());

        std::string connId = body["join_info"]["connection"].value("id","");
        std::string acctId = connId;
        auto atProd = acctId.find("@prod");
        if (atProd != std::string::npos) acctId = acctId.substr(0, atProd);

        std::string now = NowIso();
        Json cfg = body.value("config",Json::object());
        cfg["type"] = "DEFAULT"; cfg["discoverability"] = "ALL";
        cfg["sub_type"] = "default"; cfg["invite_ttl"] = 14400; cfg["intention_ttl"] = 60;

        return HttpResponse().Json({
            {"id",UuidGenerator::MakeIDNoDashes()},
            {"created_at",now},{"updated_at",now},{"config",cfg},
            {"members",Json::array({{
                {"account_id",acctId},
                {"meta",body["join_info"].value("meta",Json::object())},
                {"connections",Json::array({{
                    {"id",connId},{"connected_at",now},{"updated_at",now},
                    {"yield_leadership",false},
                    {"meta",body["join_info"]["connection"].value("meta",Json::object())}
                }})},
                {"revision",0},{"updated_at",now},{"joined_at",now},{"role","CAPTAIN"}
            }})},
            {"applicants",Json::array()},
            {"meta",body.value("meta",Json::object())},
            {"invites",Json::array()},{"revision",0},{"intentions",Json::array()}
        });
    });

    router.Patch("/party/api/v1/Fortnite/parties/:partyId", [](HttpRequest& req) {
        auto body = req.BodyJson();
        return HttpResponse().Json({
            {"id",req.Param("partyId")},
            {"config",body.is_object() ? body.value("config",Json::object()) : Json::object()},
            {"revision",0},{"updated_at",NowIso()}
        });
    });

    router.Post("/party/api/v1/Fortnite/parties/:partyId/members/:accountId/join",
                [](HttpRequest& req) {
        std::string now = NowIso();
        return HttpResponse().Json({
            {"status","JOINED"},{"party_id",req.Param("partyId")},
            {"account_id",req.Param("accountId")},
            {"joined_at",now},{"updated_at",now}
        });
    });

    router.Delete("/party/api/v1/Fortnite/parties/:partyId/members/:accountId",
                  [](HttpRequest&) {
        return HttpResponse().Status(204).NoContent();
    });

    router.Delete("/party/api/v1/Fortnite/parties/:partyId", [](HttpRequest&) {
        return HttpResponse().Status(204).NoContent();
    });

    router.Post("/party/api/v1/Fortnite/user/:accountId/pings/*", [](HttpRequest&) {
        return HttpResponse().Status(204).NoContent();
    });
    router.Delete("/party/api/v1/Fortnite/user/:accountId/pings/*", [](HttpRequest&) {
        return HttpResponse().Status(204).NoContent();
    });


    router.Get("/fortnite/api/game/v2/world/info", [](HttpRequest& req) {
        return HttpResponse().Json(TheaterService::Build(GetVer(req)));
    });


    router.Get("/fortnite/api/game/v2/br-inventory/account/*", [](HttpRequest&) {
        return HttpResponse().Json({{"stash",{{"globalcash",9999999}}}});
    });

    router.Get("/fortnite/api/game/v2/enabled_features", [](HttpRequest&) {
        return HttpResponse().Json(Json::array());
    });

    router.Get("/fortnite/api/receipts/v1/account/*/receipts", [](HttpRequest&) {
        return HttpResponse().Json(Json::array());
    });

    router.Get("/fortnite/api/game/v2/purchased-limit-offers", [](HttpRequest&) {
        return HttpResponse().Json({{"purchases",Json::array()}});
    });

    router.Get("/fortnite/api/game/v2/profiletoken/verify/*", [](HttpRequest&) {
        return HttpResponse().Status(200).NoContent();
    });

    router.Get("/fortnite/api/game/v2/tournaments/*", [](HttpRequest&) {
        return HttpResponse().Json(
            JsonUtils::ParseSafe(AssetManager::GetJSON("Athena/Tournament/tournament.json")));
    });

    router.Get("/fortnite/api/game/v2/tournamentandhistory/*", [](HttpRequest&) {
        return HttpResponse().Json(
            JsonUtils::ParseSafe(AssetManager::GetJSON("Athena/Tournament/tournamentandhistory.json")));
    });

    router.Get("/fortnite/api/game/v2/settings", [](HttpRequest&) {
        return HttpResponse().Json(
            JsonUtils::ParseSafe(AssetManager::GetJSON("epic-settings.json")));
    });

    router.Get("/socialban/api/public/v1/*", [](HttpRequest&) {
        return HttpResponse().Json({{"bans",Json::array()},{"moderation",Json::array()}});
    });

    router.Get("/fortnite/api/game/v2/leaderboards/*", [](HttpRequest&) {
        return HttpResponse().Json({{"entries",Json::array()}});
    });

    router.Get("/fortnite/api/statsv2/*", [](HttpRequest&) {
        return HttpResponse().Json({
            {"startTime",0},{"endTime",0},
            {"stats",Json::object()},{"accountId",AccountState::Get()}
        });
    });

    router.Post("/fortnite/api/statsv2/query", [](HttpRequest&) {
        return HttpResponse().Json(Json::array());
    });


    router.Get("/Builds/Fortnite/Content/CloudDir/embeddiumServer.manifest", [](HttpRequest&) {
        auto data = AssetManager::GetBinary("CloudDir/embeddiumServer.manifest");
        if (data.empty()) return HttpResponse().Status(404).NoContent();
        std::string body(reinterpret_cast<const char*>(data.data()), data.size());
        return HttpResponse().Binary(body).ContentType("application/octet-stream");
    });

    router.Get("/Builds/Fortnite/Content/CloudDir/embeddiumServer.chunk", [](HttpRequest&) {
        auto data = AssetManager::GetBinary("CloudDir/embeddiumServer.chunk");
        if (data.empty()) return HttpResponse().Status(404).NoContent();
        std::string body(reinterpret_cast<const char*>(data.data()), data.size());
        return HttpResponse().Binary(body).ContentType("application/octet-stream");
    });

    router.Get("/Builds/Fortnite/Content/CloudDir/*", [](HttpRequest&) {
        auto text = AssetManager::GetText("CloudDir/Full.ini");
        if (text.empty()) return HttpResponse().Status(404).NoContent();
        return HttpResponse().Text(std::string(text)).ContentType("application/octet-stream");
    });

    McpRoutes::RegisterAll(router);
}

} // namespace Embeddium::Routes
