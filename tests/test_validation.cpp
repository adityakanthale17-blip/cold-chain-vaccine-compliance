#include <gtest/gtest.h>
#include "validation.h"

/* Positive test: normal batch and fridge IDs should pass */
TEST(ValidationTest, ValidIdsPass)
{
    EXPECT_EQ(validate_id("VAC-2026-01"), ERR_OK);
    EXPECT_EQ(validate_id("FRIDGE-02"), ERR_OK);
    EXPECT_EQ(validate_id("ABC"), ERR_OK); /* Exact minimum length (3) */
}

/* Negative test: NULL, too short, too long, or bad characters should fail */
TEST(ValidationTest, InvalidAndNullIdsFail)
{
    EXPECT_EQ(validate_id(NULL), ERR_NULL_PTR);
    EXPECT_EQ(validate_id(""), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_id("AB"), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_id("VAC,01"), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_id("VAC 01"), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_id("THIS-ID-IS-WAY-TOO-LONG-FOR-BUFFER"), ERR_INVALID_INPUT);
}

/* Test valid vaccine names vs empty, comma, and space-only names */
TEST(ValidationTest, VaccineNameRules)
{
    EXPECT_EQ(validate_vaccine_name("Covishield"), ERR_OK);
    EXPECT_EQ(validate_vaccine_name("Flu Shot 2026"), ERR_OK);
    EXPECT_EQ(validate_vaccine_name(NULL), ERR_NULL_PTR);
    EXPECT_EQ(validate_vaccine_name("A"), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_vaccine_name("   "), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_vaccine_name("Bad,Name"), ERR_INVALID_INPUT);
}

/* Boundary test for dose counts (1 to 100000) */
TEST(ValidationTest, DoseCountBoundaries)
{
    EXPECT_EQ(validate_dose_count(1), ERR_OK);
    EXPECT_EQ(validate_dose_count(MAX_DOSE_COUNT), ERR_OK);
    EXPECT_EQ(validate_dose_count(0), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_dose_count(-10), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_dose_count(MAX_DOSE_COUNT + 1), ERR_INVALID_INPUT);
}

/* Boundary test for physical sensor range (-40.0 C to 60.0 C) */
TEST(ValidationTest, TemperatureSensorBoundaries)
{
    EXPECT_EQ(validate_temperature(-40.0), ERR_OK);
    EXPECT_EQ(validate_temperature(60.0), ERR_OK);
    EXPECT_EQ(validate_temperature(5.0), ERR_OK);
    EXPECT_EQ(validate_temperature(-40.1), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_temperature(60.1), ERR_INVALID_INPUT);
    EXPECT_EQ(validate_temperature(-999.0), ERR_INVALID_INPUT);
}
