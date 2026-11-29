// Початкова перевірка збирання: базові утиліти та перелічення.
#include "eventmgr/common/DateUtils.h"
#include "eventmgr/common/Exceptions.h"
#include "eventmgr/model/Enums.h"

#include <gtest/gtest.h>

using namespace eventmgr;

TEST(Smoke, DateAndEnumConversions) {
    const auto day = date::parse("2026-03-15");
    EXPECT_EQ(date::format(day), "2026-03-15");
    EXPECT_FALSE(date::tryParse("2026-02-30").has_value());
    EXPECT_THROW((void)date::parse("15.03.2026"), ValidationException);

    EXPECT_EQ(eventStatusFromCode(toCode(EventStatus::InProgress)), EventStatus::InProgress);
    EXPECT_FALSE(eventStatusFromCode("Unknown").has_value());
}
