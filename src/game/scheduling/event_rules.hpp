////////////////////////////////////////////////////////////////////////
// Crystal Server - an opensource roleplaying game
////////////////////////////////////////////////////////////////////////
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////

#pragma once

// Date rules of the event schedule (events.xml / events.json). Plain C++ on top of
// <ctime> (local time through std::mktime/std::localtime), no server headers, so the
// unit tests can exercise it on its own.
//
//   dated    startdate="12/12/2026" enddate="01/01/2027"  one window (the original format)
//   yearly   startdate="12/12" enddate="01/01"            every year; an end before the start
//                                                          ends in the next year
//   monthly  day="12" days="3" [months="1-8,11,12"]       every (listed) month, from the 12th
//                                                          for 3 days
//   weekday  weekday="friday" week="2" days="7" [months="3,10"]
//                                                          from the 2nd Friday of the month
//                                                          for 7 days
//
// Days are added on the calendar (std::mktime normalises the day of month), never as a
// number of seconds, so month lengths, leap years and DST changes need no special case.

#ifndef USE_PRECOMPILED_HEADERS
	#include <algorithm>
	#include <cctype>
	#include <cstdint>
	#include <cstdio>
	#include <ctime>
	#include <optional>
	#include <string>
	#include <string_view>
	#include <vector>
#endif

namespace event_rules {

	enum class Kind : uint8_t {
		Dated,
		Yearly,
		Monthly,
		Weekday,
	};

	struct Rule {
		Kind kind = Kind::Dated;
		// Dated: full dates; Yearly: month/day only
		int startYear = 0;
		int startMonth = 0;
		int startDay = 0;
		int endYear = 0;
		int endMonth = 0;
		int endDay = 0;
		// Monthly: day of month; Weekday: weekday (0 = Sunday) and its week in the month (1-5)
		int day = 0;
		int weekday = 0;
		int week = 0;
		// Monthly / Weekday: length in days
		int days = 0;
		// bit (month - 1) set = month allowed
		uint16_t months = 0x0FFF;
		// seconds after local midnight
		int startSecond = 0;
		int endSecond = 0;
	};

	struct Window {
		std::time_t start = 0;
		std::time_t end = 0;

		[[nodiscard]] bool valid() const {
			return end > 0;
		}
		[[nodiscard]] bool contains(std::time_t at) const {
			return valid() && at >= start && at <= end;
		}
	};

	inline std::time_t makeLocal(int year, int month, int day, int secondOfDay) {
		std::tm tmDate {};
		tmDate.tm_year = year - 1900;
		tmDate.tm_mon = month - 1;
		tmDate.tm_mday = day;
		tmDate.tm_hour = secondOfDay / 3600;
		tmDate.tm_min = (secondOfDay / 60) % 60;
		tmDate.tm_sec = secondOfDay % 60;
		tmDate.tm_isdst = -1;
		return std::mktime(&tmDate);
	}

	inline std::tm toLocal(std::time_t at) {
		std::tm out {};
#ifdef _WIN32
		localtime_s(&out, &at);
#else
		localtime_r(&at, &out);
#endif
		return out;
	}

	// "HH:MM" or "HH:MM:SS" -> seconds after midnight
	inline std::optional<int> parseHour(std::string_view text) {
		int hour = 0;
		int minute = 0;
		int second = 0;
		const std::string str(text);
		const int parsed = std::sscanf(str.c_str(), "%d:%d:%d", &hour, &minute, &second);
		if (parsed < 2) {
			return std::nullopt;
		}
		if (parsed == 2) {
			second = 0;
		}
		if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) {
			return std::nullopt;
		}
		return hour * 3600 + minute * 60 + second;
	}

	struct DateParts {
		int month = 0;
		int day = 0;
		int year = 0; // 0 = no year
	};

	// "MM/DD/YYYY" or "MM/DD"
	inline std::optional<DateParts> parseDate(std::string_view text) {
		DateParts parts;
		const std::string str(text);
		const int parsed = std::sscanf(str.c_str(), "%d/%d/%d", &parts.month, &parts.day, &parts.year);
		if (parsed < 2) {
			return std::nullopt;
		}
		if (parsed == 2) {
			parts.year = 0;
		}
		if (parts.month < 1 || parts.month > 12 || parts.day < 1 || parts.day > 31) {
			return std::nullopt;
		}
		return parts;
	}

	// "1,2,4-8,11,12" -> month bits; empty -> every month
	inline std::optional<uint16_t> parseMonths(std::string_view text) {
		if (text.empty()) {
			return static_cast<uint16_t>(0x0FFF);
		}
		uint16_t bits = 0;
		size_t pos = 0;
		while (pos <= text.size()) {
			const size_t comma = std::min(text.find(',', pos), text.size());
			const std::string part(text.substr(pos, comma - pos));
			int from = 0;
			int to = 0;
			const int parsed = std::sscanf(part.c_str(), "%d-%d", &from, &to);
			if (parsed < 1) {
				return std::nullopt;
			}
			if (parsed == 1) {
				to = from;
			}
			if (from < 1 || to > 12 || from > to) {
				return std::nullopt;
			}
			for (int m = from; m <= to; ++m) {
				bits = static_cast<uint16_t>(bits | (1u << (m - 1)));
			}
			pos = comma + 1;
		}
		return bits;
	}

	// "sunday".."saturday" (or the first three letters) -> 0..6
	inline std::optional<int> parseWeekday(std::string_view text) {
		static constexpr std::string_view names[] = { "sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday" };
		std::string lower;
		for (const char c : text) {
			lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
		}
		if (lower.size() < 3) {
			return std::nullopt;
		}
		for (int i = 0; i < 7; ++i) {
			if (names[i].starts_with(lower)) {
				return i;
			}
		}
		return std::nullopt;
	}

	// Every window of `rule` that starts in the years [fromYear, toYear], in start order.
	inline std::vector<Window> occurrences(const Rule &rule, int fromYear, int toYear) {
		std::vector<Window> out;
		const auto push = [&out](std::time_t start, std::time_t end) {
			if (start != static_cast<std::time_t>(-1) && end != static_cast<std::time_t>(-1) && end >= start) {
				out.push_back(Window { start, end });
			}
		};
		switch (rule.kind) {
			case Kind::Dated:
				push(makeLocal(rule.startYear, rule.startMonth, rule.startDay, rule.startSecond), makeLocal(rule.endYear, rule.endMonth, rule.endDay, rule.endSecond));
				break;
			case Kind::Yearly:
				for (int year = fromYear; year <= toYear; ++year) {
					const bool wraps = rule.endMonth < rule.startMonth || (rule.endMonth == rule.startMonth && rule.endDay < rule.startDay);
					push(makeLocal(year, rule.startMonth, rule.startDay, rule.startSecond), makeLocal(wraps ? year + 1 : year, rule.endMonth, rule.endDay, rule.endSecond));
				}
				break;
			case Kind::Monthly:
			case Kind::Weekday:
				for (int year = fromYear; year <= toYear; ++year) {
					for (int month = 1; month <= 12; ++month) {
						if ((rule.months & (1u << (month - 1))) == 0) {
							continue;
						}
						int day = rule.day;
						if (rule.kind == Kind::Weekday) {
							const int firstWeekday = toLocal(makeLocal(year, month, 1, 12 * 3600)).tm_wday;
							day = 1 + (rule.weekday - firstWeekday + 7) % 7 + 7 * (rule.week - 1);
						}
						// a day this month does not have (31st, 5th Friday) has no window
						if (toLocal(makeLocal(year, month, day, 12 * 3600)).tm_mon != month - 1) {
							continue;
						}
						push(makeLocal(year, month, day, rule.startSecond), makeLocal(year, month, day + rule.days, rule.endSecond));
					}
				}
				break;
		}
		std::ranges::sort(out, [](const Window &a, const Window &b) {
			return a.start < b.start;
		});
		return out;
	}

	struct Resolved {
		Window last; // the latest window that ended before `at`
		Window current; // the window `at` is in (the latest started, if several)
		Window next; // the earliest window that starts after `at`
	};

	inline Resolved resolve(const Rule &rule, std::time_t at) {
		const int year = toLocal(at).tm_year + 1900;
		Resolved out;
		for (const auto &window : occurrences(rule, year - 1, year + 1)) {
			if (window.contains(at)) {
				out.current = window;
			} else if (window.end < at) {
				if (!out.last.valid() || window.end > out.last.end) {
					out.last = window;
				}
			} else if (window.start > at && !out.next.valid()) {
				out.next = window;
			}
		}
		return out;
	}

	// `days` calendar days after `at`, same local time of day
	inline std::time_t addDays(std::time_t at, int days) {
		if (days == 0) {
			return at;
		}
		std::tm local = toLocal(at);
		local.tm_mday += days;
		local.tm_isdst = -1;
		return std::mktime(&local);
	}

} // namespace event_rules
