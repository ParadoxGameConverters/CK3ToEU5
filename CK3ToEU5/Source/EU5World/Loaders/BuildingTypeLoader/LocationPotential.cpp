#include "LocationPotential.h"
#include <cctype>

void EU5::LocationPotential::addWord(std::vector<std::string>& tokens, std::string& word)
{
	if (!word.empty())
		tokens.emplace_back(word);
	word.clear();
}

std::vector<std::string> EU5::LocationPotential::tokenize(const std::string& text)
{
	std::vector<std::string> tokens;
	std::string word;
	for (size_t position = 0; position < text.size(); ++position)
	{
		const auto character = text[position];
		if (character == '#')
		{
			addWord(tokens, word);
			while (position < text.size() && text[position] != '\n')
				++position;
		}
		else if (std::isspace(static_cast<unsigned char>(character)))
			addWord(tokens, word);
		else if (character == '{' || character == '}')
		{
			addWord(tokens, word);
			tokens.emplace_back(1, character);
		}
		else if (character == '=' || character == '<' || character == '>' || character == '!' || character == '?')
		{
			addWord(tokens, word);
			std::string op(1, character);
			if (position + 1 < text.size() && text[position + 1] == '=' && character != '=')
				op += text[++position];
			tokens.emplace_back(op);
		}
		else
			word += character;
	}
	addWord(tokens, word);
	return tokens;
}

bool EU5::LocationPotential::isOperator(const std::string& token)
{
	return token == "=" || token == "<" || token == ">" || token == "<=" || token == ">=" || token == "!=" || token == "?=";
}

EU5::LocationPotential::Answer EU5::LocationPotential::allOf(const std::vector<Answer>& answers)
{
	auto open = false;
	for (const auto& answer: answers)
		if (!answer)
			open = true;
		else if (!*answer)
			return false;
	if (open)
		return std::nullopt;
	return true;
}

EU5::LocationPotential::Answer EU5::LocationPotential::anyOf(const std::vector<Answer>& answers)
{
	auto open = false;
	for (const auto& answer: answers)
		if (!answer)
			open = true;
		else if (*answer)
			return true;
	if (open)
		return std::nullopt;
	return false;
}

EU5::LocationPotential::Answer EU5::LocationPotential::negate(const Answer& answer)
{
	if (!answer)
		return std::nullopt;
	return !*answer;
}

EU5::LocationPotential::Answer EU5::LocationPotential::answerLeaf(const std::string& key,
	 const std::string& op,
	 const std::string& value,
	 const LocationFacts& facts)
{
	if (op != "=")
		return std::nullopt;
	if (key == "is_coastal")
		return (value == "yes") == facts.coastal;
	if (key != "topography" && key != "vegetation" && key != "climate" && key != "raw_material")
		return std::nullopt;
	const auto& traitItr = facts.traits.find(key);
	if (traitItr == facts.traits.end())
		return std::nullopt;
	auto wanted = value;
	if (const auto colon = wanted.find(':'); colon != std::string::npos)
		wanted = wanted.substr(colon + 1); // goods:iron
	return traitItr->second == wanted;
}

EU5::LocationPotential::Answer EU5::LocationPotential::answerStatement(const std::vector<std::string>& tokens, size_t& position, const LocationFacts& facts)
{
	const auto& key = tokens[position++];
	if (position >= tokens.size() || !isOperator(tokens[position]))
		return std::nullopt; // a bare word; nothing we can read
	const auto& op = tokens[position++];
	if (position >= tokens.size())
		return std::nullopt;
	if (tokens[position] != "{")
		return answerLeaf(key, op, tokens[position++], facts);

	++position;
	const auto& answers = answerBlock(tokens, position, facts);
	if (key == "OR")
		return anyOf(answers);
	if (key == "AND")
		return allOf(answers);
	if (key == "NOT" || key == "NAND")
		return negate(allOf(answers));
	if (key == "NOR")
		return negate(anyOf(answers));
	return std::nullopt; // market = { ... }, any_neighbor_location = { ... }: another scope
}

std::vector<EU5::LocationPotential::Answer> EU5::LocationPotential::answerBlock(const std::vector<std::string>& tokens,
	 size_t& position,
	 const LocationFacts& facts)
{
	std::vector<Answer> answers;
	while (position < tokens.size())
	{
		if (tokens[position] == "}")
		{
			++position;
			break;
		}
		answers.emplace_back(answerStatement(tokens, position, facts));
	}
	return answers;
}

std::optional<bool> EU5::LocationPotential::evaluate(const std::string& potential, const LocationFacts& facts)
{
	const auto& tokens = tokenize(potential);
	size_t position = 0;
	if (position < tokens.size() && tokens[position] == "=")
		++position;
	if (position < tokens.size() && tokens[position] == "{")
		++position;
	return allOf(answerBlock(tokens, position, facts));
}
