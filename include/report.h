#ifndef REPORT_H
#define REPORT_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

ErrorCode compute_fleet_summary(const BatchStore *store, FleetSummary *out_summary);
ErrorCode export_audit_report(const char *filepath, const BatchStore *store);

#ifdef __cplusplus
}
#endif

#endif /* REPORT_H */
