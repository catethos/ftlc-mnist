#pragma once
#include "views.hpp"
#include <algorithm>
constexpr int used[] = {blur, sharp, wide, deskew, halfskew, center};
inline float evolved(const float z[][10],int d) {
    return (std::max(z[blur][d],((z[center][d]+z[center][d])+(std::max(((z[deskew][d]-z[sharp][d])+(z[deskew][d]+z[halfskew][d])),((z[center][d]+z[center][d])+z[wide][d]))+z[deskew][d])))+z[deskew][d]);
}
