#ifndef PIPELINE_H
#define PIPELINE_H

#include <DirectXMath.h>
using namespace DirectX;

extern ID3D11VertexShader* pVS;
extern ID3D11PixelShader* pPS;
extern ID3D11Buffer *pVBuffer;
extern ID3D11InputLayout *pLayout;
extern ID3D11RasterizerState* pRS;

struct Vertex {
    XMFLOAT3 pos;
    XMFLOAT4 color;
};

void InitPipeline();
void InitGraphics();
void InitRasterizer();

#endif //PIPELINE_H
