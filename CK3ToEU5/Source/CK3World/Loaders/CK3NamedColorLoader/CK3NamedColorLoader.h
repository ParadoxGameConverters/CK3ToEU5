#ifndef CK3_NAMED_COLOR_LOADER_H
#define CK3_NAMED_COLOR_LOADER_H
#include "Color.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"

/* CK3 keeps named colors in common/named_colors (colors = { red = hsv { 0.02 0.8 0.45 } }), and the save's coats of arms
 * use them by name (color1 = red). We keep these in our own color factory, apart from EU5's: a "red" in one game need not be
 * a "red" in the other.
 */

namespace CK3
{
class NamedColorLoader: commonItems::parser
{
  public:
	NamedColorLoader() = default;

	void loadNamedColors(const commonItems::ModFilesystem& modFS);
	void loadNamedColors(std::istream& theStream);

	[[nodiscard]] const auto& getColorFactory() const { return colorFactory; }

  private:
	void registerKeys();

	parser colorsParser;

	commonItems::Color::Factory colorFactory;
};
} // namespace CK3

#endif // CK3_NAMED_COLOR_LOADER_H
