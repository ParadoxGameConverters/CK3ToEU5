#ifndef EU5_LOCATION_POTENTIAL_H
#define EU5_LOCATION_POTENTIAL_H
#include <map>
#include <optional>
#include <string>
#include <vector>

/* A building's location_potential asks things of a location before EU5 lets it stand there:
 *   location_potential = { OR = { raw_material = goods:iron raw_material = goods:copper } NOT = { climate = arctic } }
 * We answer what we know of a location - topography, vegetation, climate, raw_material, is_coastal - through AND, OR, NOT and NOR.
 * Anything else (markets, development, neighbours, lakes) we can't answer, and a question we can't answer leaves the whole answer
 * open unless the rest settles it: OR = { yes ? } is yes, AND = { no ? } is no.
 */

namespace EU5
{
struct LocationFacts
{
	std::map<std::string, std::string> traits; // topography, vegetation, climate, raw_material
	bool coastal = false;
};

class LocationPotential
{
  public:
	// Yes, no, or nothing if it asks what we don't know. potential is the block, with or without its "= { }".
	[[nodiscard]] static std::optional<bool> evaluate(const std::string& potential, const LocationFacts& facts);

  private:
	using Answer = std::optional<bool>;

	[[nodiscard]] static std::vector<std::string> tokenize(const std::string& text);
	// Ends the word being read: it becomes a token, if there is any of it.
	static void addWord(std::vector<std::string>& tokens, std::string& word);
	[[nodiscard]] static bool isOperator(const std::string& token);
	[[nodiscard]] static Answer allOf(const std::vector<Answer>& answers);
	[[nodiscard]] static Answer anyOf(const std::vector<Answer>& answers);
	[[nodiscard]] static Answer negate(const Answer& answer);
	[[nodiscard]] static Answer answerLeaf(const std::string& key, const std::string& op, const std::string& value, const LocationFacts& facts);
	[[nodiscard]] static Answer answerStatement(const std::vector<std::string>& tokens, size_t& position, const LocationFacts& facts);
	// The statements up to the closing brace (or the end), each answered.
	[[nodiscard]] static std::vector<Answer> answerBlock(const std::vector<std::string>& tokens, size_t& position, const LocationFacts& facts);
};
} // namespace EU5

#endif // EU5_LOCATION_POTENTIAL_H
