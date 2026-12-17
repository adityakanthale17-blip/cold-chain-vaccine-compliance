#ifndef TYPES_H
#define TYPES_H

#define MAX_ID_LEN          20
#define MAX_NAME_LEN        40
#define MAX_READINGS        96
#define MAX_BATCHES         100
#define MAX_DOSE_COUNT      100000

#define SAMPLE_INTERVAL_MIN 15

#define SENSOR_MIN_C        (-40.0)
#define SENSOR_MAX_C        60.0
#define FREEZE_LIMIT_C      0.0
#define SAFE_MIN_C          2.0
#define SAFE_MAX_C          8.0

#define QUARANTINE_CONT_MIN 30
#define DISCARD_CONT_MIN    120
#define QUARANTINE_CUM_MIN  45
#define DISCARD_CUM_MIN     180

typedef enum {
    STATUS_UNAUDITED = 0,
    STATUS_SAFE,
    STATUS_QUARANTINE,
    STATUS_DISCARD
} ViabilityStatus;

typedef enum {
    ERR_OK = 0,
    ERR_NULL_PTR,
    ERR_INVALID_INPUT,
    ERR_DUPLICATE_ID,
    ERR_NOT_FOUND,
    ERR_STORAGE_FULL,
    ERR_EMPTY_STORE,
    ERR_FILE_IO
} ErrorCode;

typedef struct {
    double min_temp;
    double max_temp;
    int max_continuous_excursion_min;
    int total_excursion_min;
    int freeze_detected;
    int chill_detected;
    ViabilityStatus verdict;
} AuditResult;

typedef struct {
    char batch_id[MAX_ID_LEN];
    char unit_id[MAX_ID_LEN];
    char vaccine_name[MAX_NAME_LEN];
    int dose_count;
    int reading_count;
    double readings[MAX_READINGS];
    AuditResult audit;
} VaccineBatch;

typedef struct {
    VaccineBatch batches[MAX_BATCHES];
    int count;
} BatchStore;

typedef struct {
    int total_batches;
    int safe_batches;
    int quarantine_batches;
    int discard_batches;
    int unaudited_batches;
    int safe_doses;
    int quarantine_doses;
    int discard_doses;
    double compliance_rate_percent;
} FleetSummary;

#endif /* TYPES_H */
