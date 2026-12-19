#include "compliance.h"
#include "validation.h"

#include <stddef.h>

/*
 * Scans an array of 15-minute temperature readings and fills out_result
 * with min/max temps, excursion durations, and the final viability verdict.
 *
 * Returns ERR_OK on success, ERR_NULL_PTR if a pointer is NULL,
 * or ERR_INVALID_INPUT if count is out of range or any reading is a sensor fault.
 */
ErrorCode evaluate_compliance(const double *readings, int count, AuditResult *out_result)
{
    int i;
    double min_temp;
    double max_temp;
    int freeze_detected = 0;
    int chill_detected = 0;
    int current_heat_streak = 0;
    int max_heat_streak = 0;
    int total_heat_readings = 0;
    int max_continuous_min;
    int total_excursion_min;
    ViabilityStatus verdict;

    /* Always check pointers before dereferencing them */
    if (readings == NULL || out_result == NULL) {
        return ERR_NULL_PTR;
    }

    if (count <= 0 || count > MAX_READINGS) {
        return ERR_INVALID_INPUT;
    }

    /* Validate the first reading before using it to start min and max */
    if (validate_temperature(readings[0]) != ERR_OK) {
        return ERR_INVALID_INPUT;
    }

    min_temp = readings[0];
    max_temp = readings[0];

    for (i = 0; i < count; i++) {
        double temp = readings[i];

        /* Stop immediately if any reading in the array is out of sensor range */
        if (validate_temperature(temp) != ERR_OK) {
            return ERR_INVALID_INPUT;
        }

        if (temp < min_temp) {
            min_temp = temp;
        }
        if (temp > max_temp) {
            max_temp = temp;
        }

        /* Check cold thresholds: <= 0.0 C is instant freeze, 0.1..1.9 C is chill zone */
        if (temp <= FREEZE_LIMIT_C) {
            freeze_detected = 1;
        } else if (temp < SAFE_MIN_C) {
            chill_detected = 1;
        }

        /* Track consecutive and total readings above 8.0 C */
        if (temp > SAFE_MAX_C) {
            current_heat_streak++;
            total_heat_readings++;

            /*
             * Update max_heat_streak right here instead of only in the else block,
             * otherwise a heat excursion still active at the last reading gets missed.
             */
            if (current_heat_streak > max_heat_streak) {
                max_heat_streak = current_heat_streak;
            }
        } else {
            /* Temperature dropped back to <= 8.0 C, so reset the continuous streak */
            current_heat_streak = 0;
        }
    }

    /* Convert reading counts into minutes (each sample is 15 minutes apart) */
    max_continuous_min = max_heat_streak * SAMPLE_INTERVAL_MIN;
    total_excursion_min = total_heat_readings * SAMPLE_INTERVAL_MIN;

    /*
     * Decide final verdict in priority order:
     * 1. Freeze or long heat -> DISCARD
     * 2. Moderate heat or chill zone -> QUARANTINE
     * 3. Otherwise -> SAFE
     */
    if (freeze_detected) {
        verdict = STATUS_DISCARD;
    } else if (max_continuous_min >= DISCARD_CONT_MIN ||
               total_excursion_min >= DISCARD_CUM_MIN) {
        verdict = STATUS_DISCARD;
    } else if (max_continuous_min >= QUARANTINE_CONT_MIN ||
               total_excursion_min >= QUARANTINE_CUM_MIN ||
               chill_detected) {
        verdict = STATUS_QUARANTINE;
    } else {
        verdict = STATUS_SAFE;
    }

    /* Only write into out_result after the whole loop succeeds without errors */
    out_result->min_temp = min_temp;
    out_result->max_temp = max_temp;
    out_result->max_continuous_excursion_min = max_continuous_min;
    out_result->total_excursion_min = total_excursion_min;
    out_result->freeze_detected = freeze_detected;
    out_result->chill_detected = chill_detected;
    out_result->verdict = verdict;

    return ERR_OK;
}
