#pragma once
#include "../Utilities/JsonUtils.h"
#include <string>
#include <string_view>
#include <vector>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// FriendStore
//   In-memory friend list populated from embedded friendslist.json and
//   friendslist2.json assets at startup.
//
//   Thread safety: this is a single-player server — only one game session
//   connects at a time, so all HTTP requests are effectively serialized.
//   All access goes through the io_context and is strand-serialized per
//   session; since there is only one active session, no data races occur.
// ─────────────────────────────────────────────────────────────────────────────
class FriendStore {
public:
    // Load from embedded assets "friendslist.json" and "friendslist2.json".
    static void Init();

    // Returns a copy of friendslist (array of friend objects).
    // If the given accountId is not present, auto-adds it as ACCEPTED.
    static Json GetFriendList(std::string_view accountId);

    // Returns a copy of friendslist2 (object with "friends" array + metadata).
    // If the given accountId is not present, auto-adds it.
    static Json GetFriendSummary(std::string_view accountId);

    // Whether the account exists in the v1 friend list
    static bool HasFriend(std::string_view accountId);

private:
    static void AddFriendV1(std::string_view accountId);
    static void AddFriendV2(std::string_view accountId);

    static Json sFriendList_;   // array
    static Json sFriendList2_;  // object {friends:[...]}
};

} // namespace Embeddium
