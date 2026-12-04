#ifndef CK3_EMBLEM_INSTANCE_H
#define CK3_EMBLEM_INSTANCE_H
#include "Parser.h"
#include <vector>

/* instance = { position = { 0.5 0.432 } scale = { 0.35 0.35 } rotation = 12 depth = 3.01 } places an emblem (or a sub-coat) on
 * the coat. Positions target the emblem's center and are measured from the upper left corner, scale is relative to the whole
 * coat. Sub-coat instances use offset instead, measured to the sub-coat's own upper left corner.
 */

namespace CK3
{
class EmblemInstance: commonItems::parser
{
  public:
	EmblemInstance() = default;
	explicit EmblemInstance(std::istream& theStream);

	[[nodiscard]] auto getRotation() const { return rotation; }
	[[nodiscard]] auto getDepth() const { return depth; }
	[[nodiscard]] const auto& getPosition() const { return position; }
	[[nodiscard]] const auto& getScale() const { return scale; }
	[[nodiscard]] const auto& getOffset() const { return offset; }

	void defaultPosition() { position = {0.5, 0.5}; }
	void defaultOffset() { offset = {0.0, 0.0}; }

  private:
	void registerKeys();

	double rotation = 0.0;						 // Degrees, clockwise.
	double depth = 0.0;							 // Do. Not. Ask. Go to the wiki and complain there.
	std::vector<double> position;				 // Default position is the center, but only once someone asks for it.
	std::vector<double> scale = {1.0, 1.0}; // Relative to image size. Defaults to "across the entire image".
	std::vector<double> offset;				 // Used in sub-coat instances.
};
} // namespace CK3

#endif // CK3_EMBLEM_INSTANCE_H
