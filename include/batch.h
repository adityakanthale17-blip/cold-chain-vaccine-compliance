#ifndef BATCH_H
#define BATCH_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void init_batch_store(BatchStore *store);
ErrorCode add_batch(BatchStore *store, const VaccineBatch *batch);
int find_batch_by_id(const BatchStore *store, const char *batch_id);
ErrorCode set_batch_readings(BatchStore *store, const char *batch_id, const double *readings, int count);
int filter_batches_by_status(const BatchStore *store, ViabilityStatus status, int *out_indices, int max_out);

#ifdef __cplusplus
}
#endif

#endif /* BATCH_H */
