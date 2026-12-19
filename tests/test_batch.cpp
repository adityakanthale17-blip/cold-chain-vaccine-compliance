#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>
#include "batch.h"

/* Small helper function to make a valid batch quickly inside tests */
static VaccineBatch make_sample_batch(const char *id, const char *unit,
                                      const char *name, int doses)
{
    VaccineBatch b = {};
    std::snprintf(b.batch_id, MAX_ID_LEN, "%s", id);
    std::snprintf(b.unit_id, MAX_ID_LEN, "%s", unit);
    std::snprintf(b.vaccine_name, MAX_NAME_LEN, "%s", name);
    b.dose_count = doses;
    b.reading_count = 0;
    return b;
}

/* Positive test: add a batch and find it again using its ID */
TEST(BatchTest, AddAndFindBatch)
{
    BatchStore store;
    init_batch_store(&store);

    VaccineBatch b = make_sample_batch("VAC-101", "FRIDGE-01", "Covishield", 500);
    EXPECT_EQ(add_batch(&store, &b), ERR_OK);
    EXPECT_EQ(store.count, 1);

    int idx = find_batch_by_id(&store, "VAC-101");
    EXPECT_EQ(idx, 0);
    EXPECT_EQ(store.batches[idx].audit.verdict, STATUS_UNAUDITED);
    EXPECT_EQ(find_batch_by_id(&store, "MISSING-99"), -1);
}

/* Negative test: adding the same Batch ID twice should fail with ERR_DUPLICATE_ID */
TEST(BatchTest, DuplicateBatchIdIsRejected)
{
    BatchStore store;
    init_batch_store(&store);

    VaccineBatch b1 = make_sample_batch("VAC-201", "FRIDGE-01", "Covaxin", 300);
    VaccineBatch b2 = make_sample_batch("VAC-201", "FRIDGE-02", "Covaxin", 400);

    EXPECT_EQ(add_batch(&store, &b1), ERR_OK);
    EXPECT_EQ(add_batch(&store, &b2), ERR_DUPLICATE_ID);
    EXPECT_EQ(store.count, 1);
}

/* Positive test: attaching readings automatically computes the compliance status */
TEST(BatchTest, SetReadingsAutoAuditsBatch)
{
    BatchStore store;
    init_batch_store(&store);

    VaccineBatch b = make_sample_batch("VAC-301", "FRIDGE-02", "Flu Shot", 200);
    ASSERT_EQ(add_batch(&store, &b), ERR_OK);

    double temps[] = {4.2, 5.1, 8.6, 9.1, 8.4, 5.0};
    EXPECT_EQ(set_batch_readings(&store, "VAC-301", temps, 6), ERR_OK);
    EXPECT_EQ(store.batches[0].reading_count, 6);
    EXPECT_EQ(store.batches[0].audit.verdict, STATUS_QUARANTINE);
}

/* Negative test: invalid ID or corrupt temperature reading should not modify the batch */
TEST(BatchTest, SetReadingsHandlesErrorsSafely)
{
    BatchStore store;
    init_batch_store(&store);

    VaccineBatch b = make_sample_batch("VAC-302", "FRIDGE-02", "Polio", 150);
    ASSERT_EQ(add_batch(&store, &b), ERR_OK);

    double bad_temps[] = {4.0, -999.0};
    EXPECT_EQ(set_batch_readings(&store, "UNKNOWN-ID", bad_temps, 2), ERR_NOT_FOUND);
    EXPECT_EQ(set_batch_readings(&store, "VAC-302", bad_temps, 2), ERR_INVALID_INPUT);
    EXPECT_EQ(store.batches[0].reading_count, 0);
}

/* Positive test: filtering should return only batches with the requested status */
TEST(BatchTest, FilterBatchesByStatus)
{
    BatchStore store;
    init_batch_store(&store);

    VaccineBatch b1 = make_sample_batch("VAC-401", "FRIDGE-01", "Hepatitis B", 100);
    VaccineBatch b2 = make_sample_batch("VAC-402", "FRIDGE-01", "Rabies", 100);
    VaccineBatch b3 = make_sample_batch("VAC-403", "FRIDGE-02", "Tetanus", 100);
    ASSERT_EQ(add_batch(&store, &b1), ERR_OK);
    ASSERT_EQ(add_batch(&store, &b2), ERR_OK);
    ASSERT_EQ(add_batch(&store, &b3), ERR_OK);

    double safe_temps[] = {4.5, 5.0, 5.2};
    double freeze_temps[] = {4.0, -0.5, 3.0};
    ASSERT_EQ(set_batch_readings(&store, "VAC-401", safe_temps, 3), ERR_OK);
    ASSERT_EQ(set_batch_readings(&store, "VAC-402", freeze_temps, 3), ERR_OK);
    ASSERT_EQ(set_batch_readings(&store, "VAC-403", safe_temps, 3), ERR_OK);

    int matches[10];
    int count = filter_batches_by_status(&store, STATUS_SAFE, matches, 10);
    EXPECT_EQ(count, 2);
    EXPECT_EQ(matches[0], 0);
    EXPECT_EQ(matches[1], 2);
}

/* Boundary test: store should reject a new batch once MAX_BATCHES is reached */
TEST(BatchTest, StoreFullRejectsExtraBatch)
{
    BatchStore store;
    init_batch_store(&store);

    for (int i = 0; i < MAX_BATCHES; i++) {
        char id[MAX_ID_LEN];
        std::snprintf(id, sizeof(id), "VAC-%03d", i);
        VaccineBatch b = make_sample_batch(id, "FRIDGE-01", "TestVac", 50);
        ASSERT_EQ(add_batch(&store, &b), ERR_OK);
    }

    VaccineBatch extra = make_sample_batch("VAC-999", "FRIDGE-01", "TestVac", 50);
    EXPECT_EQ(add_batch(&store, &extra), ERR_STORAGE_FULL);
}
