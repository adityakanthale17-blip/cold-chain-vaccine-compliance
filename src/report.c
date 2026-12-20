#include "report.h"
#include "validation.h"

#include <stdio.h>
#include <string.h>

/*
 * Calculates total batches, doses in each status category, and the
 * percentage of audited batches that remained SAFE.
 */
ErrorCode compute_fleet_summary(const BatchStore *store, FleetSummary *out_summary)
{
    int i;
    int audited_batches;

    if (store == NULL || out_summary == NULL) {
        return ERR_NULL_PTR;
    }

    if (store->count <= 0) {
        return ERR_EMPTY_STORE;
    }

    /* Start all counters at 0 before summing */
    memset(out_summary, 0, sizeof(FleetSummary));
    out_summary->total_batches = store->count;

    for (i = 0; i < store->count; i++) {
        const VaccineBatch *b = &store->batches[i];

        switch (b->audit.verdict) {
            case STATUS_SAFE:
                out_summary->safe_batches++;
                out_summary->safe_doses += b->dose_count;
                break;
            case STATUS_QUARANTINE:
                out_summary->quarantine_batches++;
                out_summary->quarantine_doses += b->dose_count;
                break;
            case STATUS_DISCARD:
                out_summary->discard_batches++;
                out_summary->discard_doses += b->dose_count;
                break;
            case STATUS_UNAUDITED:
            default:
                out_summary->unaudited_batches++;
                break;
        }
    }

    audited_batches = out_summary->safe_batches +
                      out_summary->quarantine_batches +
                      out_summary->discard_batches;

    /* Avoid dividing by zero if no batches have been audited yet */
    if (audited_batches > 0) {
        out_summary->compliance_rate_percent =
            (100.0 * (double)out_summary->safe_batches) / (double)audited_batches;
    } else {
        out_summary->compliance_rate_percent = 0.0;
    }

    return ERR_OK;
}

/*
 * Exports a formatted text audit report to filepath (for example data/audit_report.txt).
 */
ErrorCode export_audit_report(const char *filepath, const BatchStore *store)
{
    FleetSummary summary;
    ErrorCode err;
    FILE *fp;
    int i;

    if (filepath == NULL || store == NULL) {
        return ERR_NULL_PTR;
    }

    err = compute_fleet_summary(store, &summary);
    if (err != ERR_OK) {
        return err;
    }

    fp = fopen(filepath, "w");
    if (fp == NULL) {
        return ERR_FILE_IO;
    }

    fprintf(fp, "=================================================================\n");
    fprintf(fp, "   COLD-CHAIN VACCINE STORAGE TEMPERATURE COMPLIANCE REPORT\n");
    fprintf(fp, "=================================================================\n\n");

    fprintf(fp, "FLEET SUMMARY\n");
    fprintf(fp, "-----------------------------------------------------------------\n");
    fprintf(fp, "Total Batches       : %d\n", summary.total_batches);
    fprintf(fp, "  SAFE              : %d batches (%d doses)\n",
            summary.safe_batches, summary.safe_doses);
    fprintf(fp, "  QUARANTINE        : %d batches (%d doses)\n",
            summary.quarantine_batches, summary.quarantine_doses);
    fprintf(fp, "  DISCARD           : %d batches (%d doses)\n",
            summary.discard_batches, summary.discard_doses);
    fprintf(fp, "  UNAUDITED         : %d batches\n", summary.unaudited_batches);
    fprintf(fp, "Compliance Rate     : %.1f%%\n\n", summary.compliance_rate_percent);

    fprintf(fp, "BATCH DETAILS\n");
    fprintf(fp, "-----------------------------------------------------------------\n");
    fprintf(fp, "%-14s %-11s %-7s %-12s %-10s %s\n",
            "Batch ID", "Unit ID", "Doses", "Min/Max (C)", "Heat(min)", "Status");
    fprintf(fp, "-----------------------------------------------------------------\n");

    for (i = 0; i < store->count; i++) {
        const VaccineBatch *b = &store->batches[i];

        if (b->reading_count > 0) {
            fprintf(fp, "%-14s %-11s %-7d %4.1f / %-5.1f %-10d %s\n",
                    b->batch_id,
                    b->unit_id,
                    b->dose_count,
                    b->audit.min_temp,
                    b->audit.max_temp,
                    b->audit.total_excursion_min,
                    status_to_string(b->audit.verdict));
        } else {
            fprintf(fp, "%-14s %-11s %-7d %-12s %-10s %s\n",
                    b->batch_id,
                    b->unit_id,
                    b->dose_count,
                    "N/A",
                    "N/A",
                    status_to_string(b->audit.verdict));
        }
    }

    fprintf(fp, "=================================================================\n");

    if (ferror(fp) || fclose(fp) != 0) {
        return ERR_FILE_IO;
    }

    return ERR_OK;
}
