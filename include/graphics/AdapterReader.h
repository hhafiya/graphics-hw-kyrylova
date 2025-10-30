#ifndef ADAPTERREADER_H
#define ADAPTERREADER_H

#include "ErrorLogger.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <vector>

class AdapterData {
public:
    explicit AdapterData(IDXGIAdapter* pAdapter);
    IDXGIAdapter* pAdapter;
    DXGI_ADAPTER_DESC desc;
};

class AdapterReader {
public:
    static std::vector<AdapterData> GetAdapters();
private:
    static std::vector<AdapterData> adapters;
};
#endif //ADAPTERREADER_H
