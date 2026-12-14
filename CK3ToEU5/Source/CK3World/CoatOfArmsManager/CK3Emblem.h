#ifndef CK3_EMBLEM_H
#define CK3_EMBLEM_H
#include "CK3EmblemInstance.h"
#include "Color.h"
#include "Parser.h"
#include <optional>

/* colored_emblem = { texture = "ce_eagle_double.dds" color1 = yellow color2 = yellow color3 = black instance = { ... } }
 * textured_emblem = { texture = "te_griffin_01.dds" instance = { ... } }
 * Without an instance, an emblem sits in the middle at full scale. Colors come by name more often than not.
 */

namespace CK3
{
class Emblem: commonItems::parser
{
  public:
	Emblem() = default;
	Emblem(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] const auto& getTexture() const { return texture; }
	[[nodiscard]] const auto& getColor1() const { return color1; }
	[[nodiscard]] const auto& getColor2() const { return color2; }
	[[nodiscard]] const auto& getColor3() const { return color3; }
	[[nodiscard]] const auto& getMask() const { return mask; }
	[[nodiscard]] const auto& getInstances() const { return instances; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	[[nodiscard]] static commonItems::Color readColor(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	std::optional<std::string> texture;
	std::optional<commonItems::Color> color1;
	std::optional<commonItems::Color> color2;
	std::optional<commonItems::Color> color3;
	std::vector<int> mask; // which pattern colors the emblem is drawn on.
	std::vector<EmblemInstance> instances;
};
} // namespace CK3

#endif // CK3_EMBLEM_H
