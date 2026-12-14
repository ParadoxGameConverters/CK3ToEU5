#ifndef CK3_WAR_H
#define CK3_WAR_H
#include "Date.h"
#include "Parser.h"
#include <optional>
#include <vector>

namespace CK3
{
class War: commonItems::parser
{
  public:
	War() = default;
	explicit War(std::istream& theStream);

	[[nodiscard]] auto getAttacker() const { return attacker; }
	[[nodiscard]] auto getDefender() const { return defender; }
	[[nodiscard]] const auto& getAttackers() const { return attackers; }
	[[nodiscard]] const auto& getDefenders() const { return defenders; }
	[[nodiscard]] const auto& getTargetedTitles() const { return targetedTitles; }
	[[nodiscard]] const auto& getStartDate() const { return startDate; }
	[[nodiscard]] const auto& getCasusBelli() const { return casusBelli; }

  private:
	void registerKeys();

	parser casusBelliParser;

	long long attacker = 0;				 // who declared it, per the casus belli
	long long defender = 0;				 // whom it was declared on
	std::vector<long long> attackers; // everyone on the attacking side, leader included
	std::vector<long long> defenders;
	std::vector<long long> targetedTitles;
	std::optional<date> startDate;
	std::string casusBelli;
};
} // namespace CK3

#endif // CK3_WAR_H
