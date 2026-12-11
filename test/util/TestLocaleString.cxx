// SPDX-License-Identifier: BSD-2-Clause
// author: Max Kellermann <max.kellermann@gmail.com>

#include "util/LocaleString.hxx"

#include <gtest/gtest.h>

#include <clocale>
#include <string>

using std::string_view_literals::operator""sv;

class LocaleStringTest : public testing::Test {
	std::string saved_locale;

protected:
	void SetUp() override {
		saved_locale = std::setlocale(LC_CTYPE, nullptr);
		if (std::setlocale(LC_CTYPE, "C.UTF-8") == nullptr)
			GTEST_SKIP() << "No UTF-8 locale available";
	}

	void TearDown() override {
		std::setlocale(LC_CTYPE, saved_locale.c_str());
	}
};

static std::size_t
LastCharOffset(std::string_view s) noexcept
{
	return LastCharMB(s) - s.data();
}

TEST_F(LocaleStringTest, LastCharMB)
{
	EXPECT_EQ(LastCharOffset(""sv), 0U);
	EXPECT_EQ(LastCharOffset("abc"sv), 2U);
	EXPECT_EQ(LastCharOffset("aä"sv), 1U);
	EXPECT_EQ(LastCharOffset("a日"sv), 1U);

	/* incomplete */
	EXPECT_EQ(LastCharOffset("a\xe6\x97"sv), 1U);

	/* invalid */
	EXPECT_EQ(LastCharOffset("abc\xff"sv), 3U);
	EXPECT_EQ(LastCharOffset("\xff"sv), 0U);
	EXPECT_EQ(LastCharOffset("ä\x80"sv), 2U);
	EXPECT_EQ(LastCharOffset("\x80\x80"sv), 1U);
}
