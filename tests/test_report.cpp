#include <gtest/gtest.h>
#include <cstdio>
#include "batch.h"
#include "file_handler.h"
#include "report.h"

/* Helper to build a test batch quickly */
static VaccineBatch make_batch(const char *id, const char *unit,
                               const char *name, int doses)
{
    VaccineBatch b = {};
    std::snprintf(b.batch_id, MAX_ID_LEN, "%s", id);
    std::snprintf(b.unit_id, MAX_ID_LEN, "%s", unit);
    std::snprintf(b.vaccine_name, MAX_NAME_LEN, "%s", name);
    b.dose_count = doses;
    return b;
}

/* Positive test: verify dose totals and compliance percentage across mixed statuses */
TEST(ReportTest, FleetSummaryCalculatesTotalsCorrectly)
{
    BatchStore store;
    FleetSummary summary;
    init_batch_store(&store);

    VaccineBatch b1 = make_batch("VAC-01", "FRIDGE-01", "Covishield", 500);
    VaccineBatch b2 = make_batch("VAC-02", "FRIDGE-02", "Covaxin", 300);
    VaccineBatch b3 = make_batch("VAC-03", "FRIDGE-03", "Polio", 200);
    VaccineBatch b4 = make_batch("VAC-04", "FRIDGE-04", "Rabies", 100);

    ASSERT_EQ(add_batch(&store, &b1), ERR_OK);
    ASSERT_EQ(add_batch(&store, &b2), ERR_OK);
    ASSERT_EQ(add_batch(&store, &b3), ERR_OK);
    ASSERT_EQ(add_batch(&store, &b4), ERR_OK);

    double safe_temps[] = {4.0, 5.0, 6.0};
    double quar_temps[] = {4.0, 8.6, 8.9, 5.0};
    double freeze_temps[] = {4.0, 0.0, 4.0};

    ASSERT_EQ(set_batch_readings(&store, "VAC-01", safe_temps, 3), ERR_OK);
    ASSERT_EQ(set_batch_readings(&store, "VAC-02", quar_temps, 4), ERR_OK);
    ASSERT_EQ(set_batch_readings(&store, "VAC-03", freeze_temps, 3), ERR_OK);
    /* Leave VAC-04 unaudited */

    EXPECT_EQ(compute_fleet_summary(&store, &summary), ERR_OK);
    EXPECT_EQ(summary.total_batches, 4);
    EXPECT_EQ(summary.safe_batches, 1);
    EXPECT_EQ(summary.quarantine_batches, 1);
    EXPECT_EQ(summary.discard_batches, 1);
    EXPECT_EQ(summary.unaudited_batches, 1);
    EXPECT_EQ(summary.safe_doses, 500);
    EXPECT_EQ(summary.quarantine_doses, 300);
    EXPECT_EQ(summary.discard_doses, 200);
    /* 1 safe out of 3 audited batches = 33.33% */
    EXPECT_NEAR(summary.compliance_rate_percent, 33.33, 0.1);
}

/* Negative test: empty store and NULL pointers return errors */
TEST(ReportTest, EmptyStoreAndNullPointersFail)
{
    BatchStore empty_store;
    FleetSummary summary;
    init_batch_store(&empty_store);

    EXPECT_EQ(compute_fleet_summary(&empty_store, &summary), ERR_EMPTY_STORE);
    EXPECT_EQ(compute_fleet_summary(NULL, &summary), ERR_NULL_PTR);
    EXPECT_EQ(compute_fleet_summary(&empty_store, NULL), ERR_NULL_PTR);
}

/* Positive test: saving to CSV and loading back preserves data and verdicts */
TEST(FileHandlerTest, SaveAndLoadCsvRoundTrip)
{
    const char *temp_file = "data/test_roundtrip.csv";
    BatchStore original;
    BatchStore loaded;
    init_batch_store(&original);
    init_batch_store(&loaded);

    VaccineBatch b = make_batch("VAC-555", "FRIDGE-09", "Covishield", 250);
    ASSERT_EQ(add_batch(&original, &b), ERR_OK);

    double temps[] = {4.5, 5.1, 8.7, 9.0, 5.0};
    ASSERT_EQ(set_batch_readings(&original, "VAC-555", temps, 5), ERR_OK);

    ASSERT_EQ(save_batches_csv(temp_file, &original), ERR_OK);
    ASSERT_EQ(load_batches_csv(temp_file, &loaded), ERR_OK);

    EXPECT_EQ(loaded.count, 1);
    EXPECT_STREQ(loaded.batches[0].batch_id, "VAC-555");
    EXPECT_EQ(loaded.batches[0].dose_count, 250);
    EXPECT_EQ(loaded.batches[0].reading_count, 5);
    EXPECT_EQ(loaded.batches[0].audit.verdict, STATUS_QUARANTINE);

    /* Clean up the temporary file created during the test */
    std::remove(temp_file);
}
