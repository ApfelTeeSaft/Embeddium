#pragma once
#include "../Utilities/JsonUtils.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// ItemShopService
//   Builds the full storefront catalog response by merging the embedded
//   catalog.json template with catalog_config.json daily/featured entries.
// ─────────────────────────────────────────────────────────────────────────────
class ItemShopService {
public:
    // Build catalog once at startup; result is immutable after that.
    static void Init();

    // Returns the pre-built catalog JSON
    static const Json& GetCatalog();

private:
    static Json sCatalog_;
};

} // namespace Embeddium
