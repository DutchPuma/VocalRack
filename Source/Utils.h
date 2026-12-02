#pragma once

#include <cstring>

// Kijkt of twee waardes exact gelijk zijn, zonder de -Wfloat-equal warning.
// We gebruiken dit alleen om te zien of een knop veranderd is.
template <typename T>
inline bool sameValue (T a, T b) noexcept
{
    return std::memcmp (&a, &b, sizeof (T)) == 0;
}
