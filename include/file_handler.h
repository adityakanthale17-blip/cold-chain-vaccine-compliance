#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

ErrorCode save_batches_csv(const char *filepath, const BatchStore *store);
ErrorCode load_batches_csv(const char *filepath, BatchStore *store);
ErrorCode import_temperature_log(const char *filepath, double *out_readings, int max_readings, int *out_count);

#ifdef __cplusplus
}
#endif

#endif /* FILE_HANDLER_H */
