#include "batch.h"
#include "file_handler.h"
#include "report.h"
#include "validation.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATA_CSV_PATH   "data/batches.csv"
#define REPORT_OUT_PATH "data/audit_report.txt"
#define INPUT_BUF_LEN   256

/*
 * Reads one full line of text safely using fgets() instead of scanf().
 * Returns:
 *   1 if the line fit cleanly inside buffer,
 *   0 if we hit EOF (for example Ctrl+D),
 *  -1 if the user typed more characters than buffer can hold.
 */
static int read_line(const char *prompt, char *buffer, size_t size)
{
    char *newline;

    if (prompt != NULL) {
        printf("%s", prompt);
    }

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    newline = strchr(buffer, '\n');
    if (newline != NULL) {
        *newline = '\0';
        /* Also remove '\r' just in case Windows-style line endings show up */
        if (newline > buffer && *(newline - 1) == '\r') {
            *(newline - 1) = '\0';
        }
        return 1;
    }

    /*
     * If no '\n' was found and the buffer is completely full, the user typed
     * too much text. Clear out the leftover characters from stdin so they
     * don't accidentally get read by the next menu prompt.
     */
    if (strlen(buffer) == size - 1) {
        int ch = getchar();
        if (ch != '\n' && ch != EOF) {
            while ((ch = getchar()) != '\n' && ch != EOF) {
                /* discard leftover characters */
            }
            return -1;
        }
    }

    return 1;
}

/*
 * Reads a whole integer from the user and rejects letters or mixed text like "12abc".
 * Returns 1 on valid int, 0 on EOF, or -1 on invalid input.
 */
static int read_int(const char *prompt, int *out_value)
{
    char line[64];
    const char *p;
    char *endptr = NULL;
    long parsed;
    int status = read_line(prompt, line, sizeof(line));

    if (status <= 0) {
        return status;
    }

    p = line;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }

    if (*p == '\0') {
        return -1;
    }

    errno = 0;
    parsed = strtol(p, &endptr, 10);
    if (errno != 0 || endptr == p) {
        return -1;
    }

    /* Skip trailing spaces and make sure nothing else is left on the line */
    while (*endptr != '\0' && isspace((unsigned char)*endptr)) {
        endptr++;
    }
    if (*endptr != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
        return -1;
    }

    *out_value = (int)parsed;
    return 1;
}

/*
 * Reads a decimal number (double) safely for temperature entries.
 * Returns 1 on valid number, 0 on EOF, or -1 on invalid input.
 */
static int read_double(const char *prompt, double *out_value)
{
    char line[64];
    const char *p;
    char *endptr = NULL;
    double parsed;
    int status = read_line(prompt, line, sizeof(line));

    if (status <= 0) {
        return status;
    }

    p = line;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }

    if (*p == '\0') {
        return -1;
    }

    errno = 0;
    parsed = strtod(p, &endptr);
    if (errno != 0 || endptr == p) {
        return -1;
    }

    while (*endptr != '\0' && isspace((unsigned char)*endptr)) {
        endptr++;
    }
    if (*endptr != '\0') {
        return -1;
    }

    *out_value = parsed;
    return 1;
}

/* Prints full details and compliance results for a single batch */
static void print_batch_details(const VaccineBatch *b)
{
    printf("\n--------------------------------------------------\n");
    printf("Batch ID       : %s\n", b->batch_id);
    printf("Storage Unit   : %s\n", b->unit_id);
    printf("Vaccine Name   : %s\n", b->vaccine_name);
    printf("Dose Count     : %d\n", b->dose_count);
    printf("Readings Logged: %d (interval: %d min)\n",
           b->reading_count, SAMPLE_INTERVAL_MIN);

    if (b->reading_count > 0) {
        printf("Min / Max Temp : %.1f C / %.1f C\n",
               b->audit.min_temp, b->audit.max_temp);
        printf("Max Heat Streak: %d min\n", b->audit.max_continuous_excursion_min);
        printf("Total Heat Time: %d min\n", b->audit.total_excursion_min);
        printf("Freeze Detected: %s\n", b->audit.freeze_detected ? "YES (<= 0.0 C)" : "No");
        printf("Chill Detected : %s\n", b->audit.chill_detected ? "YES (0.1 - 1.9 C)" : "No");
    }

    printf("Status Verdict : %s\n", status_to_string(b->audit.verdict));
    printf("--------------------------------------------------\n");
}

/* Prints a compact one-line-per-batch table for listing or filtering */
static void print_batch_table_header(void)
{
    printf("\n%-14s %-11s %-18s %-7s %-10s %s\n",
           "Batch ID", "Unit ID", "Vaccine", "Doses", "Readings", "Status");
    printf("------------------------------------------------------------------------\n");
}

static void print_batch_table_row(const VaccineBatch *b)
{
    printf("%-14s %-11s %-18s %-7d %-10d %s\n",
           b->batch_id,
           b->unit_id,
           b->vaccine_name,
           b->dose_count,
           b->reading_count,
           status_to_string(b->audit.verdict));
}

/* Menu Option 1: Collect new batch info, validate, and store it */
static void handle_add_batch(BatchStore *store)
{
    VaccineBatch batch;
    ErrorCode err;
    int status;

    memset(&batch, 0, sizeof(batch));
    printf("\n--- Add New Vaccine Batch ---\n");

    status = read_line("Enter Batch ID (e.g. VAC-2026-04): ",
                       batch.batch_id, sizeof(batch.batch_id));
    if (status != 1) {
        printf("Error: Batch ID input was cancelled or too long (max %d chars).\n",
               MAX_ID_LEN - 1);
        return;
    }

    status = read_line("Enter Storage Unit ID (e.g. FRIDGE-04): ",
                       batch.unit_id, sizeof(batch.unit_id));
    if (status != 1) {
        printf("Error: Storage Unit ID was cancelled or too long (max %d chars).\n",
               MAX_ID_LEN - 1);
        return;
    }

    status = read_line("Enter Vaccine Name (e.g. Covishield): ",
                       batch.vaccine_name, sizeof(batch.vaccine_name));
    if (status != 1) {
        printf("Error: Vaccine name was cancelled or too long (max %d chars).\n",
               MAX_NAME_LEN - 1);
        return;
    }

    status = read_int("Enter Dose Count (1 - 100000): ", &batch.dose_count);
    if (status != 1) {
        printf("Error: Please enter a valid whole number for dose count.\n");
        return;
    }

    err = add_batch(store, &batch);
    if (err != ERR_OK) {
        printf("Failed to add batch: %s\n", error_to_string(err));
        return;
    }

    printf("Success: Batch '%s' added (Status: UNAUDITED).\n", batch.batch_id);
}

/* Menu Option 2: Attach 15-min temperature readings (file or manual) and auto-audit */
static void handle_attach_readings(BatchStore *store)
{
    char batch_id[MAX_ID_LEN];
    double readings[MAX_READINGS];
    int count = 0;
    int mode = 0;
    int idx;
    int status;
    ErrorCode err;

    if (store->count == 0) {
        printf("\nNo batches in store. Add a batch first.\n");
        return;
    }

    printf("\n--- Import / Enter Temperature Readings ---\n");
    status = read_line("Enter Batch ID to audit: ", batch_id, sizeof(batch_id));
    if (status != 1) {
        printf("Error: Invalid Batch ID input.\n");
        return;
    }

    /* Check if the batch exists before asking for all the readings */
    idx = find_batch_by_id(store, batch_id);
    if (idx < 0) {
        printf("Error: %s\n", error_to_string(ERR_NOT_FOUND));
        return;
    }

    printf("  1. Import from temperature log file (e.g. data/sample_log.txt)\n");
    printf("  2. Enter readings manually\n");
    status = read_int("Choose input method (1 or 2): ", &mode);
    if (status != 1 || (mode != 1 && mode != 2)) {
        printf("Error: Invalid choice. Returning to main menu.\n");
        return;
    }

    if (mode == 1) {
        char filepath[INPUT_BUF_LEN];
        status = read_line("Enter log file path: ", filepath, sizeof(filepath));
        if (status != 1 || filepath[0] == '\0') {
            printf("Error: Invalid file path.\n");
            return;
        }

        err = import_temperature_log(filepath, readings, MAX_READINGS, &count);
        if (err != ERR_OK) {
            printf("Failed to import log file: %s\n", error_to_string(err));
            return;
        }
    } else {
        int i;
        status = read_int("How many 15-min readings to enter (1 - 96)? ", &count);
        if (status != 1 || count < 1 || count > MAX_READINGS) {
            printf("Error: Reading count must be between 1 and %d.\n", MAX_READINGS);
            return;
        }

        for (i = 0; i < count; i++) {
            char prompt[64];
            double temp = 0.0;

            snprintf(prompt, sizeof(prompt), "  Reading %d/%d (deg C): ", i + 1, count);
            status = read_double(prompt, &temp);
            if (status != 1) {
                printf("Error: Invalid number entered. Audit cancelled.\n");
                return;
            }

            if (validate_temperature(temp) != ERR_OK) {
                printf("Error: %.2f C is outside sensor range (%.1f to %.1f C). Audit cancelled.\n",
                       temp, SENSOR_MIN_C, SENSOR_MAX_C);
                return;
            }

            readings[i] = temp;
        }
    }

    err = set_batch_readings(store, batch_id, readings, count);
    if (err != ERR_OK) {
        printf("Compliance audit failed: %s\n", error_to_string(err));
        return;
    }

    printf("\nCompliance audit complete (%d readings processed):\n", count);
    print_batch_details(&store->batches[idx]);
}

/* Menu Option 3: View all batches, search one by ID, or filter by status */
static void handle_search_or_filter(const BatchStore *store)
{
    int choice = 0;
    int status;

    if (store->count == 0) {
        printf("\nNo batch records stored yet.\n");
        return;
    }

    printf("\n--- Search / Filter Batches ---\n");
    printf("  1. View all batches\n");
    printf("  2. Search by Batch ID\n");
    printf("  3. Filter by Viability Status\n");

    status = read_int("Enter option (1 - 3): ", &choice);
    if (status != 1) {
        printf("Error: Invalid selection.\n");
        return;
    }

    if (choice == 1) {
        int i;
        print_batch_table_header();
        for (i = 0; i < store->count; i++) {
            print_batch_table_row(&store->batches[i]);
        }
    } else if (choice == 2) {
        char batch_id[MAX_ID_LEN];
        int idx;

        status = read_line("Enter Batch ID to search: ", batch_id, sizeof(batch_id));
        if (status != 1) {
            printf("Error: Invalid Batch ID.\n");
            return;
        }

        idx = find_batch_by_id(store, batch_id);
        if (idx < 0) {
            printf("Result: %s\n", error_to_string(ERR_NOT_FOUND));
        } else {
            print_batch_details(&store->batches[idx]);
        }
    } else if (choice == 3) {
        int status_choice = 0;
        ViabilityStatus target;
        int indices[MAX_BATCHES];
        int matches;
        int i;

        printf("  1. SAFE\n");
        printf("  2. QUARANTINE\n");
        printf("  3. DISCARD\n");
        printf("  4. UNAUDITED\n");

        status = read_int("Select status to filter (1 - 4): ", &status_choice);
        if (status != 1 || status_choice < 1 || status_choice > 4) {
            printf("Error: Invalid status choice.\n");
            return;
        }

        switch (status_choice) {
            case 1:  target = STATUS_SAFE;       break;
            case 2:  target = STATUS_QUARANTINE; break;
            case 3:  target = STATUS_DISCARD;    break;
            default: target = STATUS_UNAUDITED;  break;
        }

        matches = filter_batches_by_status(store, target, indices, MAX_BATCHES);
        if (matches == 0) {
            printf("No batches found with status %s.\n", status_to_string(target));
        } else {
            print_batch_table_header();
            for (i = 0; i < matches; i++) {
                print_batch_table_row(&store->batches[indices[i]]);
            }
        }
    } else {
        printf("Error: Please pick 1, 2, or 3.\n");
    }
}

/* Menu Option 4: Show fleet compliance summary and write data/audit_report.txt */
static void handle_export_report(const BatchStore *store)
{
    FleetSummary summary;
    ErrorCode err;

    err = compute_fleet_summary(store, &summary);
    if (err != ERR_OK) {
        printf("\nCannot generate report: %s\n", error_to_string(err));
        return;
    }

    printf("\n--- Fleet Compliance Summary ---\n");
    printf("Total Batches   : %d\n", summary.total_batches);
    printf("  SAFE          : %d (%d doses)\n", summary.safe_batches, summary.safe_doses);
    printf("  QUARANTINE    : %d (%d doses)\n", summary.quarantine_batches, summary.quarantine_doses);
    printf("  DISCARD       : %d (%d doses)\n", summary.discard_batches, summary.discard_doses);
    printf("  UNAUDITED     : %d\n", summary.unaudited_batches);
    printf("Compliance Rate : %.1f%%\n", summary.compliance_rate_percent);

    err = export_audit_report(REPORT_OUT_PATH, store);
    if (err != ERR_OK) {
        printf("Error saving report file: %s\n", error_to_string(err));
        return;
    }

    printf("Success: Detailed report written to '%s'.\n", REPORT_OUT_PATH);
}

static void print_main_menu(void)
{
    printf("\n==================================================\n");
    printf("  COLD-CHAIN VACCINE TEMPERATURE COMPLIANCE TOOL\n");
    printf("==================================================\n");
    printf("  1. Add New Vaccine Batch\n");
    printf("  2. Import / Enter Temperature Readings & Audit\n");
    printf("  3. Search / Filter Batches\n");
    printf("  4. Export Compliance Audit Report\n");
    printf("  5. Save & Exit\n");
    printf("==================================================\n");
}

int main(void)
{
    BatchStore store;
    ErrorCode err;
    int running = 1;

    init_batch_store(&store);

    /* Load existing saved records on startup if data/batches.csv exists */
    err = load_batches_csv(DATA_CSV_PATH, &store);
    if (err == ERR_OK) {
        printf("Loaded %d batch record(s) from '%s'.\n", store.count, DATA_CSV_PATH);
    } else if (err == ERR_FILE_IO) {
        printf("No existing '%s' found. Starting with an empty batch store.\n", DATA_CSV_PATH);
    } else {
        printf("Warning: Could not load '%s' (%s). Starting with an empty store.\n",
               DATA_CSV_PATH, error_to_string(err));
        init_batch_store(&store);
    }

    while (running) {
        int choice = 0;
        int status;

        print_main_menu();
        status = read_int("Enter choice (1 - 5): ", &choice);

        if (status == 0) {
            /* Stop cleanly if input stream closes (EOF) */
            printf("\nInput ended. Saving data before exit...\n");
            err = save_batches_csv(DATA_CSV_PATH, &store);
            if (err != ERR_OK) {
                printf("Warning: Save failed (%s).\n", error_to_string(err));
            }
            break;
        }

        if (status < 0) {
            printf("Invalid choice. Please enter a number from 1 to 5.\n");
            continue;
        }

        switch (choice) {
            case 1:
                handle_add_batch(&store);
                break;
            case 2:
                handle_attach_readings(&store);
                break;
            case 3:
                handle_search_or_filter(&store);
                break;
            case 4:
                handle_export_report(&store);
                break;
            case 5:
                err = save_batches_csv(DATA_CSV_PATH, &store);
                if (err != ERR_OK) {
                    printf("Error saving data to '%s': %s\n",
                           DATA_CSV_PATH, error_to_string(err));
                } else {
                    printf("Saved %d batch record(s) to '%s'. Goodbye!\n",
                           store.count, DATA_CSV_PATH);
                }
                running = 0;
                break;
            default:
                printf("Invalid choice. Please enter a number from 1 to 5.\n");
                break;
        }
    }

    return 0;
}
