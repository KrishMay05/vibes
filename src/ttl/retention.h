#pragma once

#include "../storage/series.h"
#include "tsdb/schema.h"
#include <cstdint>

namespace tsdb {
namespace ttl {

// Sort the series (if needed) then strip records older than cutoff_ts.
void apply_retention(storage::Series& series, const Schema& schema, int64_t cutoff_ts);

} // namespace ttl
} // namespace tsdb
