#include <gtest/gtest.h>
#include "compliance.h"

/* Positive test: all readings safely inside 2.0 C to 8.0 C */
TEST(ComplianceTest, AllReadingsSafe)
{
    double readings[] = {4.0, 5.2, 6.1, 4.8};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 4, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_SAFE);
    EXPECT_DOUBLE_EQ(result.min_temp, 4.0);
    EXPECT_DOUBLE_EQ(result.max_temp, 6.1);
    EXPECT_EQ(result.max_continuous_excursion_min, 0);
    EXPECT_EQ(result.total_excursion_min, 0);
    EXPECT_EQ(result.freeze_detected, 0);
}

/* Boundary test: exact 2.0 C and 8.0 C are still inside the safe range */
TEST(ComplianceTest, ExactSafeBoundariesPass)
{
    double readings[] = {2.0, 5.0, 8.0};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 3, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_SAFE);
    EXPECT_EQ(result.chill_detected, 0);
    EXPECT_EQ(result.max_continuous_excursion_min, 0);
}

/* Positive test: a single 15-min door-open spike is allowed (still SAFE) */
TEST(ComplianceTest, SingleDoorOpenSpikeIsSafe)
{
    double readings[] = {4.2, 8.5, 5.0};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 3, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_SAFE);
    EXPECT_EQ(result.max_continuous_excursion_min, 15);
    EXPECT_EQ(result.total_excursion_min, 15);
}

/* Positive test: 3 consecutive readings above 8.0 C (45 min) -> QUARANTINE */
TEST(ComplianceTest, ContinuousHeatTriggersQuarantine)
{
    double readings[] = {4.2, 5.1, 8.6, 9.1, 8.4, 5.0};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 6, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_QUARANTINE);
    EXPECT_EQ(result.max_continuous_excursion_min, 45);
    EXPECT_EQ(result.total_excursion_min, 45);
    EXPECT_DOUBLE_EQ(result.max_temp, 9.1);
}

/* Boundary test: make sure a heat streak active at the very last element is counted */
TEST(ComplianceTest, HeatStreakAtEndOfArrayIsCounted)
{
    double readings[] = {5.0, 8.5, 8.7};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 3, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_QUARANTINE);
    EXPECT_EQ(result.max_continuous_excursion_min, 30);
}

/* Boundary test: exact 0.0 C triggers instant freeze DISCARD */
TEST(ComplianceTest, ExactZeroDegreesTriggersFreezeDiscard)
{
    double readings[] = {4.0, 0.0, 4.5};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 3, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_DISCARD);
    EXPECT_EQ(result.freeze_detected, 1);
}

/* Positive test: chill zone (0.1 to 1.9 C) triggers QUARANTINE, not freeze */
TEST(ComplianceTest, ChillZoneTriggersQuarantine)
{
    double readings[] = {4.0, 1.5, 4.2};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 3, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_QUARANTINE);
    EXPECT_EQ(result.chill_detected, 1);
    EXPECT_EQ(result.freeze_detected, 0);
}

/* Boundary test: 8 consecutive readings above 8.0 C (120 min) -> DISCARD */
TEST(ComplianceTest, ProlongedContinuousHeatTriggersDiscard)
{
    double readings[] = {9.0, 9.1, 8.9, 9.2, 9.0, 8.8, 9.3, 9.1};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(readings, 8, &result), ERR_OK);
    EXPECT_EQ(result.verdict, STATUS_DISCARD);
    EXPECT_EQ(result.max_continuous_excursion_min, 120);
}

/* Negative tests: NULL pointers, invalid counts, and sensor fault readings */
TEST(ComplianceTest, InvalidAndNullInputsReturnErrors)
{
    double valid_readings[] = {4.0, 5.0};
    double corrupt_readings[] = {4.0, -999.0, 5.0};
    AuditResult result;

    EXPECT_EQ(evaluate_compliance(NULL, 2, &result), ERR_NULL_PTR);
    EXPECT_EQ(evaluate_compliance(valid_readings, 2, NULL), ERR_NULL_PTR);
    EXPECT_EQ(evaluate_compliance(valid_readings, 0, &result), ERR_INVALID_INPUT);
    EXPECT_EQ(evaluate_compliance(valid_readings, MAX_READINGS + 1, &result), ERR_INVALID_INPUT);
    EXPECT_EQ(evaluate_compliance(corrupt_readings, 3, &result), ERR_INVALID_INPUT);
}
