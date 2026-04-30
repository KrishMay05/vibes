#pragma once

#include "tsdb/iterator.h"
#include "tsdb/schema.h"
#include "../storage/series.h"
#include <cstdint>
#include <utility>

namespace tsdb {
namespace query {

// Binary-search range query over a sorted Series.
// Sorts the series if needed before querying.
// Returns [begin, end) for records with timestamp in [start_ts, end_ts].
std::pair<Iterator, Iterator> range_query(
    storage::Series& series,
    const Schema&    schema,
    int64_t          start_ts,
    int64_t          end_ts);

} // namespace query
} // namespace tsdb
