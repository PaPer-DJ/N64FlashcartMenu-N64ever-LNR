#ifndef LNR_SNAPSHOTS_H
#define LNR_SNAPSHOTS_H
#include <stdbool.h>
bool snapshot_export(const char *prefix);
bool snapshot_request(const char *prefix);
bool snapshot_apply(const char *prefix);
#endif
