#ifndef COMPLIANCE_H
#define COMPLIANCE_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

ErrorCode evaluate_compliance(const double *readings, int count, AuditResult *out_result);

#ifdef __cplusplus
}
#endif

#endif /* COMPLIANCE_H */
