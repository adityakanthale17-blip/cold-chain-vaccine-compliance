#include "validation.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

/* Minimum lengths from our data dictionary so we don't hardcode numbers */
#define MIN_ID_LEN     3
#define MIN_NAME_LEN   2
#define MIN_DOSE_COUNT 1

/*
 * Checks if a batch ID or storage unit ID is valid.
 * Needs to be 3 to 19 chars, only letters, numbers, or '-' (no spaces/commas).
 */
ErrorCode validate_id(const char *id)
{
    size_t len;
    size_t i;

    /* Check NULL first so strlen() doesn't crash with a segfault */
    if (id == NULL) {
        return ERR_NULL_PTR;
    }

    len = strlen(id);
    if (len < MIN_ID_LEN || len >= MAX_ID_LEN) {
        return ERR_INVALID_INPUT;
    }

    for (i = 0; i < len; i++) {
        /* Cast to unsigned char so isalnum() behaves safely on all characters */
        unsigned char ch = (unsigned char)id[i];
        if (!isalnum(ch) && ch != '-') {
            return ERR_INVALID_INPUT;
        }
    }

    return ERR_OK;
}

/*
 * Checks if the vaccine name is valid (2 to 39 chars, not just spaces,
 * and no commas because commas would break our CSV file columns later).
 */
ErrorCode validate_vaccine_name(const char *name)
{
    size_t len;
    size_t i;
    int has_visible_char = 0;

    if (name == NULL) {
        return ERR_NULL_PTR;
    }

    len = strlen(name);
    if (len < MIN_NAME_LEN || len >= MAX_NAME_LEN) {
        return ERR_INVALID_INPUT;
    }

    for (i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)name[i];

        if (ch == ',') {
            return ERR_INVALID_INPUT;
        }

        if (!isspace(ch)) {
            has_visible_char = 1;
        }
    }

    /* Reject strings that are only blank spaces like "   " */
    if (!has_visible_char) {
        return ERR_INVALID_INPUT;
    }

    return ERR_OK;
}

/*
 * Dose count must be at least 1 and within our upper limit.
 */
ErrorCode validate_dose_count(int doses)
{
    if (doses < MIN_DOSE_COUNT || doses > MAX_DOSE_COUNT) {
        return ERR_INVALID_INPUT;
    }

    return ERR_OK;
}

/*
 * Checks if a temperature reading is physically possible for the sensor.
 * Anything outside -40.0 C to 60.0 C is treated as a broken sensor reading.
 */
ErrorCode validate_temperature(double temp_c)
{
    /* Writing the check this way with '!' also rejects NaN values cleanly */
    if (!(temp_c >= SENSOR_MIN_C && temp_c <= SENSOR_MAX_C)) {
        return ERR_INVALID_INPUT;
    }

    return ERR_OK;
}

/*
 * Converts an ErrorCode enum into a readable message for main.c to print.
 */
const char *error_to_string(ErrorCode err)
{
    switch (err) {
        case ERR_OK:
            return "Success";
        case ERR_NULL_PTR:
            return "Internal error: null pointer passed";
        case ERR_INVALID_INPUT:
            return "Invalid input value or format";
        case ERR_DUPLICATE_ID:
            return "A batch with this ID already exists";
        case ERR_NOT_FOUND:
            return "Requested batch was not found";
        case ERR_STORAGE_FULL:
            return "Storage limit reached; cannot add more batches";
        case ERR_EMPTY_STORE:
            return "No batch records available";
        case ERR_FILE_IO:
            return "File read/write operation failed";
        default:
            return "Unknown error";
    }
}

/*
 * Converts a ViabilityStatus enum into a label for display and CSV saving.
 */
const char *status_to_string(ViabilityStatus status)
{
    switch (status) {
        case STATUS_UNAUDITED:
            return "UNAUDITED";
        case STATUS_SAFE:
            return "SAFE";
        case STATUS_QUARANTINE:
            return "QUARANTINE";
        case STATUS_DISCARD:
            return "DISCARD";
        default:
            return "UNKNOWN";
    }
}
