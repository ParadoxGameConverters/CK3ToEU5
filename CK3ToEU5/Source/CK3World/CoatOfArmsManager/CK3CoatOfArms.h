#ifndef CK3_COAT_OF_ARMS_H
#define CK3_COAT_OF_ARMS_H
#include "CK3Emblem.h"
#include "Color.h"
#include "Parser.h"
#include <optional>

/* A textual coat of arms from coat_of_arms={ coat_of_arms_manager_database={ 2={ pattern="pattern_solid.dds" color1=red ... } } }.
 * EU5 speaks the same language, so we keep the definition whole and leave the drawing to the game.
 *
 * Sub-coats (sub = { ... }) are coats of their own, placed by the instances at this level. A coat may also say parent = "k_england",
 * meaning it builds on that title's coat; we link that once titles and coats are both in.
 */

namespace CK3
{
class CoatOfArms: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	CoatOfArms() = default;
	CoatOfArms(std::istream& theStream, long long theID, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getPattern() const { return pattern; }
	[[nodiscard]] const auto& getColor1() const { return color1; }
	[[nodiscard]] const auto& getColor2() const { return color2; }
	[[nodiscard]] const auto& getColor3() const { return color3; }
	[[nodiscard]] const auto& getTexturedEmblems() const { return texturedEmblems; }
	[[nodiscard]] const auto& getColoredEmblems() const { return coloredEmblems; }
	[[nodiscard]] const auto& getSubs() const { return subs; }
	[[nodiscard]] const auto& getInstances() const { return instances; }
	[[nodiscard]] const auto& getParentName() const { return parentName; } // a title name.
	[[nodiscard]] const auto& getParent() const { return parent; }

	void setParent(const std::shared_ptr<CoatOfArms>& theParent) { parent = theParent; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	[[nodiscard]] static commonItems::Color readColor(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	long long ID = 0;
	std::optional<std::string> pattern;
	std::optional<commonItems::Color> color1; // mask: 255, 0, 0 - red
	std::optional<commonItems::Color> color2; // mask: 255, 255, 0 - yellow
	std::optional<commonItems::Color> color3; // mask: 255, 255, 255 - white
	std::vector<Emblem> texturedEmblems;
	std::vector<Emblem> coloredEmblems;
	std::vector<std::shared_ptr<CoatOfArms>> subs; // These are sub-coats. They are recursive!
	std::vector<EmblemInstance> instances;			  // Used to position sub-coats.
	std::optional<std::string> parentName;
	std::shared_ptr<CoatOfArms> parent;
};
} // namespace CK3

#endif // CK3_COAT_OF_ARMS_H
