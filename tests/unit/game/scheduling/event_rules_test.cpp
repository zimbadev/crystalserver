#include "pch.hpp"

#include <boost/ut.hpp>

#include "game/scheduling/event_rules.hpp"

using namespace boost::ut;
using namespace event_rules;

namespace {
	constexpr int serverSave = 10 * 3600;

	std::string local(std::time_t at) {
		const auto tm = toLocal(at);
		return fmt::format("{:04}-{:02}-{:02} {:02}:{:02}", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min);
	}

	std::string window(const Window &w) {
		return w.valid() ? local(w.start) + " -> " + local(w.end) : std::string("-");
	}

	Rule yearly(int startMonth, int startDay, int endMonth, int endDay) {
		Rule rule;
		rule.kind = Kind::Yearly;
		rule.startMonth = startMonth;
		rule.startDay = startDay;
		rule.endMonth = endMonth;
		rule.endDay = endDay;
		rule.startSecond = serverSave;
		rule.endSecond = serverSave;
		return rule;
	}

	Rule monthly(int day, int days, const char* months = "") {
		Rule rule;
		rule.kind = Kind::Monthly;
		rule.day = day;
		rule.days = days;
		rule.months = parseMonths(months).value_or(0);
		rule.startSecond = serverSave;
		rule.endSecond = serverSave;
		return rule;
	}

	Rule weekdayRule(int weekday, int week, int days, const char* months) {
		Rule rule;
		rule.kind = Kind::Weekday;
		rule.weekday = weekday;
		rule.week = week;
		rule.days = days;
		rule.months = parseMonths(months).value_or(0);
		rule.startSecond = serverSave;
		rule.endSecond = serverSave;
		return rule;
	}

	std::time_t at(int year, int month, int day, int hour, int minute = 0) {
		return makeLocal(year, month, day, hour * 3600 + minute * 60);
	}
}

suite<"event_rules"> eventRulesParseTest = [] {
	test("parseDate reads dates with and without a year") = [] {
		const auto dated = parseDate("01/08/2025");
		expect(dated.has_value() && dated->month == 1 && dated->day == 8 && dated->year == 2025);
		const auto yearlyDate = parseDate("12/12");
		expect(yearlyDate.has_value() && yearlyDate->month == 12 && yearlyDate->day == 12 && yearlyDate->year == 0);
		expect(!parseDate("13/01").has_value());
		expect(!parseDate("12").has_value());
	};

	test("parseHour reads HH:MM and HH:MM:SS") = [] {
		expect(eq(parseHour("10:00").value_or(-1), 36000));
		expect(eq(parseHour("23:59:59").value_or(-1), 86399));
		expect(!parseHour("24:00").has_value());
		expect(!parseHour("10").has_value());
	};

	test("parseMonths reads lists and ranges") = [] {
		expect(eq(parseMonths("").value_or(0), 0x0FFF));
		expect(eq(parseMonths("3,10").value_or(0), (1 << 2) | (1 << 9)));
		expect(eq(parseMonths("1,2,4-8,11,12").value_or(0), 0x0FFF & ~((1 << 2) | (1 << 8) | (1 << 9))));
		expect(!parseMonths("0").has_value());
		expect(!parseMonths("8-4").has_value());
	};

	test("parseWeekday reads names") = [] {
		expect(eq(parseWeekday("friday").value_or(-1), 5));
		expect(eq(parseWeekday("Sun").value_or(-1), 0));
		expect(!parseWeekday("xyz").has_value());
	};
};

suite<"event_rules"> eventRulesResolveTest = [] {
	test("a dated window keeps its own hours") = [] {
		Rule rule;
		rule.kind = Kind::Dated;
		rule.startYear = 2025;
		rule.startMonth = 1;
		rule.startDay = 8;
		rule.endYear = 2025;
		rule.endMonth = 1;
		rule.endDay = 15;
		rule.endSecond = 86399;
		const auto resolved = resolve(rule, at(2025, 1, 15, 23));
		expect(eq(window(resolved.current), std::string("2025-01-08 00:00 -> 2025-01-15 23:59")));
		expect(!resolve(rule, at(2025, 1, 16, 0, 1)).current.valid());
	};

	test("a yearly window ends in the next year when its end is before its start") = [] {
		const auto christmas = yearly(12, 12, 1, 1);
		const auto during = resolve(christmas, at(2026, 12, 20, 12));
		expect(eq(window(during.current), std::string("2026-12-12 10:00 -> 2027-01-01 10:00")));
		expect(eq(window(during.last), std::string("2025-12-12 10:00 -> 2026-01-01 10:00")));
		expect(eq(window(during.next), std::string("2027-12-12 10:00 -> 2028-01-01 10:00")));

		expect(eq(window(resolve(christmas, at(2027, 1, 1, 9, 59)).current), std::string("2026-12-12 10:00 -> 2027-01-01 10:00")));
		const auto after = resolve(christmas, at(2027, 1, 1, 10, 1));
		expect(!after.current.valid());
		expect(eq(window(after.last), std::string("2026-12-12 10:00 -> 2027-01-01 10:00")));
		expect(eq(window(after.next), std::string("2027-12-12 10:00 -> 2028-01-01 10:00")));
	};

	test("a yearly window starts at server save, not at midnight") = [] {
		const auto valentine = yearly(2, 14, 2, 15);
		expect(!resolve(valentine, at(2027, 2, 14, 9)).current.valid());
		expect(resolve(valentine, at(2027, 2, 14, 11)).current.valid());
		expect(resolve(valentine, at(2027, 2, 15, 9)).current.valid());
		expect(!resolve(valentine, at(2027, 2, 15, 11)).current.valid());
	};

	test("a monthly window skips the months it is not listed in") = [] {
		const auto lastCreep = monthly(20, 5, "1,2,4-8,11,12");
		const auto march = resolve(lastCreep, at(2026, 3, 21, 12));
		expect(!march.current.valid());
		expect(eq(window(march.last), std::string("2026-02-20 10:00 -> 2026-02-25 10:00")));
		expect(eq(window(march.next), std::string("2026-04-20 10:00 -> 2026-04-25 10:00")));
		const auto october = resolve(lastCreep, at(2026, 10, 1, 12));
		expect(eq(window(october.last), std::string("2026-08-20 10:00 -> 2026-08-25 10:00")));
		expect(eq(window(october.next), std::string("2026-11-20 10:00 -> 2026-11-25 10:00")));
	};

	test("a monthly window on a day a month does not have is skipped") = [] {
		const auto lastDay = monthly(31, 1);
		const auto april = resolve(lastDay, at(2026, 4, 15, 12));
		expect(eq(window(april.last), std::string("2026-03-31 10:00 -> 2026-04-01 10:00")));
		expect(eq(window(april.next), std::string("2026-05-31 10:00 -> 2026-06-01 10:00")));
	};

	test("a monthly window crosses into the next month") = [] {
		const auto fullMoon = monthly(30, 3);
		expect(eq(window(resolve(fullMoon, at(2026, 2, 1, 12)).current), std::string("2026-01-30 10:00 -> 2026-02-02 10:00")));
	};

	test("the 29th of February exists only in leap years") = [] {
		const auto leapDay = monthly(29, 1, "2");
		const auto resolved = resolve(leapDay, at(2027, 6, 1, 12));
		expect(!resolved.last.valid());
		expect(eq(window(resolved.next), std::string("2028-02-29 10:00 -> 2028-03-01 10:00")));
	};

	test("the n-th weekday of a month") = [] {
		// 2nd Friday of March and October, for 7 days
		const auto festival = weekdayRule(5, 2, 7, "3,10");
		expect(eq(window(resolve(festival, at(2026, 3, 14, 12)).current), std::string("2026-03-13 10:00 -> 2026-03-20 10:00")));
		const auto summer = resolve(festival, at(2026, 6, 1, 12));
		expect(eq(window(summer.last), std::string("2026-03-13 10:00 -> 2026-03-20 10:00")));
		expect(eq(window(summer.next), std::string("2026-10-09 10:00 -> 2026-10-16 10:00")));
		// a 5th Friday most months do not have
		const auto fifth = weekdayRule(5, 5, 1, "");
		for (const auto &w : occurrences(fifth, 2026, 2026)) {
			expect(toLocal(w.start).tm_wday == 5 && toLocal(w.start).tm_mday > 28);
		}
	};

	test("days are added on the calendar, keeping the time of day") = [] {
		// a week across the March and October DST changes of most zones keeps 10:00
		expect(eq(local(addDays(at(2026, 3, 25, 10), 7)), std::string("2026-04-01 10:00")));
		expect(eq(local(addDays(at(2026, 10, 22, 10), 7)), std::string("2026-10-29 10:00")));
		expect(eq(local(addDays(at(2026, 12, 30, 10), 3)), std::string("2027-01-02 10:00")));
	};
};
