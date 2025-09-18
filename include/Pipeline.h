#ifndef PIPELINE_H
#define PIPELINE_H

#include <DirectXMath.h>
using namespace DirectX;

extern ID3D11VertexShader* pVS;
extern ID3D11PixelShader* pPS;
extern ID3D11Buffer *pVBuffer;
extern ID3D11InputLayout *pLayout;

struct Vertex {
    XMFLOAT3 pos;
    XMFLOAT4 color;
};

void InitPipeline();
void InitGraphics();

#endif //PIPELINE_H
