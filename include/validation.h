#ifndef VALIDATION_H
#define VALIDATION_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

ErrorCode validate_id(const char *id);
ErrorCode validate_vaccine_name(const char *name);
ErrorCode validate_dose_count(int doses);
ErrorCode validate_temperature(double temp_c);
const char *error_to_string(ErrorCode err);
const char *status_to_string(ViabilityStatus status);

#ifdef __cplusplus
}
#endif

#endif /* VALIDATION_H */
