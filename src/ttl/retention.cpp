#include "retention.h"

namespace tsdb {
namespace ttl {

void apply_retention(storage::Series& series, const Schema& schema, int64_t cutoff_ts) {
    series.sort_if_needed(schema.record_size);
    series.trim_before(cutoff_ts, schema.record_size);
}

} // namespace ttl
} // namespace tsdb
