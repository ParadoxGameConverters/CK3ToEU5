#include "CK3Text.h"

std::string CK3::cleanUpText(const std::string& text)
{
	// A \x15 opens a code that runs to the next space; \x15! closes one. What's between is what the player sees.
	std::string clean;
	for (size_t position = 0; position < text.size(); ++position)
	{
		if (text[position] == '\x15')
		{
			if (position + 1 < text.size() && text[position + 1] == '!')
				++position;
			else if (const auto space = text.find(' ', position); space != std::string::npos)
				position = space;
			else
				break;
			continue;
		}
		if (text[position] == '\\' && position + 1 < text.size() && text[position + 1] == '"')
			continue; // The save escapes quotes; the localization writer will do its own.
		clean += text[position];
	}
	return clean;
}
