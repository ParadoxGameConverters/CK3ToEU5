#ifndef CK3_TEXT_H
#define CK3_TEXT_H
#include <string>

/* Texts the player wrote or the game composed come in the save with CK3's link and formatting codes, the save's \x15 standing in
 * for the #. A house named after the house it branched from reads, in full:
 *   localized_name="\x15ONCLICK:DYNASTY_HOUSE,25556 \x15TOOLTIP:DYNASTY_HOUSE,25556 \x15L; Ononomiya-ryū\x15!\x15!\x15!"
 * and the player sees Ononomiya-ryū.
 */

namespace CK3
{
// What the player reads of a CK3 text: no link and formatting codes, no save escapes.
[[nodiscard]] std::string cleanUpText(const std::string& text);
} // namespace CK3

#endif // CK3_TEXT_H
