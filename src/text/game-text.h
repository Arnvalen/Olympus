#ifndef GAME_TEXT_H
#define GAME_TEXT_H

#include <string>

// The original's texts (Zeus_Text.eng, adventures) are Windows-1252, SDL_ttf
// wants UTF-8. Text that is already valid UTF-8 is returned unchanged.
std::string toDisplayUtf8(const std::string& text);

#endif // GAME_TEXT_H
