#include "batch.h"
#include "compliance.h"
#include "validation.h"

#include <stddef.h>
#include <string.h>

/*
 * Resets the whole BatchStore to 0 before we use it,
 * so there is no leftover garbage data in memory.
 */
void init_batch_store(BatchStore *store)
{
    if (store == NULL) {
        return;
    }

    memset(store, 0, sizeof(BatchStore));
}

/*
 * Searches for a batch using its Batch ID.
 * Returns the array index (0 or higher) if found, or -1 if not found.
 */
int find_batch_by_id(const BatchStore *store, const char *batch_id)
{
    int i;

    if (store == NULL || batch_id == NULL) {
        return -1;
    }

    for (i = 0; i < store->count; i++) {
        /* strcmp returns 0 when both strings match completely */
        if (strcmp(store->batches[i].batch_id, batch_id) == 0) {
            return i;
        }
    }

    return -1;
}

/*
 * Validates and adds a new vaccine batch into the store.
 * If the batch already has temperature readings attached, it runs the
 * compliance check right away before saving it into the array.
 */
ErrorCode add_batch(BatchStore *store, const VaccineBatch *batch)
{
    VaccineBatch clean_batch;
    ErrorCode err;

    if (store == NULL || batch == NULL) {
        return ERR_NULL_PTR;
    }

    /* Make sure we don't write past the end of the fixed batches array */
    if (store->count < 0 || store->count >= MAX_BATCHES) {
        return ERR_STORAGE_FULL;
    }

    /* Validate every field before accepting the record */
    err = validate_id(batch->batch_id);
    if (err != ERR_OK) {
        return err;
    }

    err = validate_id(batch->unit_id);
    if (err != ERR_OK) {
        return err;
    }

    err = validate_vaccine_name(batch->vaccine_name);
    if (err != ERR_OK) {
        return err;
    }

    err = validate_dose_count(batch->dose_count);
    if (err != ERR_OK) {
        return err;
    }

    /* Reject if another batch already uses this exact Batch ID */
    if (find_batch_by_id(store, batch->batch_id) >= 0) {
        return ERR_DUPLICATE_ID;
    }

    if (batch->reading_count < 0 || batch->reading_count > MAX_READINGS) {
        return ERR_INVALID_INPUT;
    }

    /* Build a clean copy initialized to 0 so no fields are left uninitialized */
    memset(&clean_batch, 0, sizeof(clean_batch));

    /*
     * Since validation already checked the string lengths fit inside the arrays,
     * copying strlen() + 1 bytes safely copies the text plus the '\0' terminator.
     */
    memcpy(clean_batch.batch_id, batch->batch_id, strlen(batch->batch_id) + 1);
    memcpy(clean_batch.unit_id, batch->unit_id, strlen(batch->unit_id) + 1);
    memcpy(clean_batch.vaccine_name, batch->vaccine_name, strlen(batch->vaccine_name) + 1);
    clean_batch.dose_count = batch->dose_count;

    if (batch->reading_count > 0) {
        /* Audit the readings first; if any reading is corrupt, don't add the batch */
        err = evaluate_compliance(batch->readings, batch->reading_count, &clean_batch.audit);
        if (err != ERR_OK) {
            return err;
        }

        clean_batch.reading_count = batch->reading_count;
        memcpy(clean_batch.readings, batch->readings,
               (size_t)batch->reading_count * sizeof(double));
    } else {
        clean_batch.reading_count = 0;
        clean_batch.audit.verdict = STATUS_UNAUDITED;
    }

    store->batches[store->count] = clean_batch;
    store->count++;

    return ERR_OK;
}

/*
 * Attaches a new array of temperature readings to an existing batch
 * and automatically updates its compliance audit result.
 */
ErrorCode set_batch_readings(BatchStore *store, const char *batch_id,
                             const double *readings, int count)
{
    int index;
    AuditResult new_audit;
    ErrorCode err;

    if (store == NULL || batch_id == NULL || readings == NULL) {
        return ERR_NULL_PTR;
    }

    index = find_batch_by_id(store, batch_id);
    if (index < 0) {
        return ERR_NOT_FOUND;
    }

    /* Run compliance check on a temporary struct first so bad data doesn't overwrite old data */
    err = evaluate_compliance(readings, count, &new_audit);
    if (err != ERR_OK) {
        return err;
    }

    memcpy(store->batches[index].readings, readings, (size_t)count * sizeof(double));
    store->batches[index].reading_count = count;
    store->batches[index].audit = new_audit;

    return ERR_OK;
}

/*
 * Finds all batches that have a matching ViabilityStatus (like STATUS_QUARANTINE)
 * and stores their array indexes in out_indices. Returns how many were found.
 */
int filter_batches_by_status(const BatchStore *store, ViabilityStatus status,
                             int *out_indices, int max_out)
{
    int i;
    int match_count = 0;

    if (store == NULL || out_indices == NULL || max_out <= 0) {
        return 0;
    }

    for (i = 0; i < store->count; i++) {
        if (store->batches[i].audit.verdict == status) {
            if (match_count < max_out) {
                out_indices[match_count] = i;
                match_count++;
            }
        }
    }

    return match_count;
}
