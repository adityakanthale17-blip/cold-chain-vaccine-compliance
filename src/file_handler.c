#include "file_handler.h"
#include "batch.h"
#include "validation.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Big enough to hold one full CSV line with up to 96 temperature readings */
#define MAX_LINE_LEN 2048

/* Removes trailing newline ('\n' or '\r') characters left behind by fgets() */
static void strip_newline(char *line)
{
    size_t len = strlen(line);

    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[len - 1] = '\0';
        len--;
    }
}

/*
 * Safely converts a string to an int using strtol().
 * Rejects text like "12abc" or empty strings instead of returning 0 like atoi() does.
 */
static ErrorCode parse_int_strict(const char *text, int *out_value)
{
    char *endptr = NULL;
    long parsed;

    if (text == NULL || out_value == NULL || text[0] == '\0') {
        return ERR_INVALID_INPUT;
    }

    errno = 0;
    parsed = strtol(text, &endptr, 10);

    if (errno != 0 || endptr == text || *endptr != '\0') {
        return ERR_INVALID_INPUT;
    }

    if (parsed < INT_MIN || parsed > INT_MAX) {
        return ERR_INVALID_INPUT;
    }

    *out_value = (int)parsed;
    return ERR_OK;
}

/*
 * Saves every batch in the store to a CSV file.
 * Readings are separated by ';' inside the last column so they don't clash with CSV commas.
 */
ErrorCode save_batches_csv(const char *filepath, const BatchStore *store)
{
    FILE *fp;
    int i;
    int j;

    if (filepath == NULL || store == NULL) {
        return ERR_NULL_PTR;
    }

    fp = fopen(filepath, "w");
    if (fp == NULL) {
        return ERR_FILE_IO;
    }

    /* Write the column header line first */
    if (fprintf(fp, "batch_id,unit_id,vaccine_name,dose_count,reading_count,readings\n") < 0) {
        fclose(fp);
        return ERR_FILE_IO;
    }

    for (i = 0; i < store->count; i++) {
        const VaccineBatch *b = &store->batches[i];

        if (fprintf(fp, "%s,%s,%s,%d,%d,",
                    b->batch_id, b->unit_id, b->vaccine_name,
                    b->dose_count, b->reading_count) < 0) {
            fclose(fp);
            return ERR_FILE_IO;
        }

        if (b->reading_count == 0) {
            /* Use '-' as a placeholder when a batch has no readings yet */
            if (fprintf(fp, "-\n") < 0) {
                fclose(fp);
                return ERR_FILE_IO;
            }
        } else {
            for (j = 0; j < b->reading_count; j++) {
                if (fprintf(fp, "%.2f%s", b->readings[j],
                            (j < b->reading_count - 1) ? ";" : "\n") < 0) {
                    fclose(fp);
                    return ERR_FILE_IO;
                }
            }
        }
    }

    if (ferror(fp) || fclose(fp) != 0) {
        return ERR_FILE_IO;
    }

    return ERR_OK;
}

/*
 * Loads saved vaccine batches from a CSV file into store.
 * Every row is validated and audited using add_batch() as it is read.
 */
ErrorCode load_batches_csv(const char *filepath, BatchStore *store)
{
    FILE *fp;
    char line[MAX_LINE_LEN];

    if (filepath == NULL || store == NULL) {
        return ERR_NULL_PTR;
    }

    fp = fopen(filepath, "r");
    if (fp == NULL) {
        return ERR_FILE_IO;
    }

    init_batch_store(store);

    /* Skip the CSV header line; if the file is empty, return cleanly */
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return ERR_OK;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *tok_batch_id;
        char *tok_unit_id;
        char *tok_name;
        char *tok_doses;
        char *tok_rcount;
        char *tok_readings;
        VaccineBatch batch;
        ErrorCode err;
        int i;

        strip_newline(line);
        if (line[0] == '\0') {
            continue;
        }

        /* Split the line by commas into its 6 columns */
        tok_batch_id = strtok(line, ",");
        tok_unit_id = strtok(NULL, ",");
        tok_name = strtok(NULL, ",");
        tok_doses = strtok(NULL, ",");
        tok_rcount = strtok(NULL, ",");
        tok_readings = strtok(NULL, "");

        if (tok_batch_id == NULL || tok_unit_id == NULL || tok_name == NULL ||
            tok_doses == NULL || tok_rcount == NULL) {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        /* Check string lengths before copying into fixed-size struct fields */
        if (strlen(tok_batch_id) >= MAX_ID_LEN ||
            strlen(tok_unit_id) >= MAX_ID_LEN ||
            strlen(tok_name) >= MAX_NAME_LEN) {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        memset(&batch, 0, sizeof(batch));
        memcpy(batch.batch_id, tok_batch_id, strlen(tok_batch_id) + 1);
        memcpy(batch.unit_id, tok_unit_id, strlen(tok_unit_id) + 1);
        memcpy(batch.vaccine_name, tok_name, strlen(tok_name) + 1);

        if (parse_int_strict(tok_doses, &batch.dose_count) != ERR_OK ||
            parse_int_strict(tok_rcount, &batch.reading_count) != ERR_OK) {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        if (batch.reading_count < 0 || batch.reading_count > MAX_READINGS) {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        if (batch.reading_count > 0) {
            const char *p = tok_readings;

            if (p == NULL) {
                fclose(fp);
                return ERR_INVALID_INPUT;
            }

            /*
             * Walk through semicolon-separated numbers using strtod() instead of
             * calling strtok() again, because strtok() can only track one string at a time.
             */
            for (i = 0; i < batch.reading_count; i++) {
                char *endptr = NULL;
                double temp = strtod(p, &endptr);

                if (endptr == p) {
                    fclose(fp);
                    return ERR_INVALID_INPUT;
                }

                batch.readings[i] = temp;
                p = endptr;

                if (i < batch.reading_count - 1) {
                    if (*p != ';') {
                        fclose(fp);
                        return ERR_INVALID_INPUT;
                    }
                    p++;
                } else if (*p != '\0') {
                    fclose(fp);
                    return ERR_INVALID_INPUT;
                }
            }
        }

        /* add_batch() handles validation, duplicate checks, and auto-auditing */
        err = add_batch(store, &batch);
        if (err != ERR_OK) {
            fclose(fp);
            return err;
        }
    }

    fclose(fp);
    return ERR_OK;
}

/*
 * Imports 15-minute temperature readings from a plain text logger file
 * (one temperature number per line; blank lines and '#' comments are skipped).
 */
ErrorCode import_temperature_log(const char *filepath, double *out_readings,
                                 int max_readings, int *out_count)
{
    FILE *fp;
    char line[256];
    int count = 0;

    if (filepath == NULL || out_readings == NULL || out_count == NULL) {
        return ERR_NULL_PTR;
    }

    if (max_readings <= 0 || max_readings > MAX_READINGS) {
        return ERR_INVALID_INPUT;
    }

    fp = fopen(filepath, "r");
    if (fp == NULL) {
        return ERR_FILE_IO;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        const char *p = line;
        char *endptr = NULL;
        double temp;

        strip_newline(line);

        /* Skip leading spaces on the line */
        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }

        /* Skip blank lines and comment lines starting with '#' */
        if (*p == '\0' || *p == '#') {
            continue;
        }

        temp = strtod(p, &endptr);
        if (endptr == p) {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        /* Make sure there is no leftover text after the number */
        while (*endptr != '\0' && isspace((unsigned char)*endptr)) {
            endptr++;
        }
        if (*endptr != '\0') {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        if (validate_temperature(temp) != ERR_OK) {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        if (count >= max_readings) {
            fclose(fp);
            return ERR_INVALID_INPUT;
        }

        out_readings[count] = temp;
        count++;
    }

    fclose(fp);

    /* An empty log file with zero readings should be rejected */
    if (count == 0) {
        return ERR_INVALID_INPUT;
    }

    *out_count = count;
    return ERR_OK;
}
