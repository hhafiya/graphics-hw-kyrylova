#ifndef CONSTANTBUFFERTYPES_H
#define CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>

struct CB_VS_vertexshader {
    float xOffset = 0;
    // float padding[3]; needed for 16 bytes alignment
    float yOffset = 0;
};
// 8bytes->16bytes
#endif //CONSTANTBUFFERTYPES_H
