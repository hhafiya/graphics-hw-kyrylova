#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "AdapterReader.h"

class Graphics {
public:
    bool Initialize(HWND hWnd, int width, int height);
    void Render();
private:
  bool InitializeDirectX(HWND hWnd, int width, int height);

  Microsoft::WRL::ComPtr<ID3D11Device> device;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
  Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain;
  Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;

};
#endif //GRAPHICS_H
