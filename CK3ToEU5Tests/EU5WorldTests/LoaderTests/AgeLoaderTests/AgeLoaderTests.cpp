#include "AgeLoader/AgeLoader.h"
#include "CommonFunctions.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::AgeLoader prepareAges()
{
	std::stringstream input;
	input << "age_1_traditions = { year = 1 price_stability = 1 }\n";
	input << "age_2_renaissance = { year = 1342 }\n";
	input << "age_3_discovery = { year = 1437 }\n";
	EU5::AgeLoader ageLoader;
	ageLoader.loadAges(input);
	return ageLoader;
}
} // namespace

TEST(EU5World_AgeLoaderTests, theWorldStartsInTheLatestAgeThatHasBegun)
{
	const auto ageLoader = prepareAges();

	EXPECT_EQ("age_1_traditions", ageLoader.getAgeForDate(date("1337.4.1")));
	EXPECT_EQ("age_2_renaissance", ageLoader.getAgeForDate(date("1342.1.1")));
	EXPECT_EQ("age_3_discovery", ageLoader.getAgeForDate(date("1444.11.11")));
}

TEST(EU5World_AgeLoaderTests, agesWithoutAYearAreIgnored)
{
	std::stringstream input;
	input << "age_1_traditions = { year = 1 }\n";
	input << "age_of_nonsense = { price_stability = 1 }\n";
	input << "age_of_more_nonsense = { year = soon }\n";
	EU5::AgeLoader ageLoader;

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	ageLoader.loadAges(input);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(ageLoader.getAges(), testing::ElementsAre(testing::Pair("age_1_traditions", 1)));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Age age_of_nonsense has no year it starts in. Ignoring it."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Age year soon is not a number."));
}

TEST(EU5World_AgeLoaderTests, withoutAgesTheWorldStartsInTheFirst)
{
	const EU5::AgeLoader ageLoader;

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto& age = ageLoader.getAgeForDate(date("1337.4.1"));
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("age_1_traditions", age);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] No age has begun by 1337.4.1."));
}
