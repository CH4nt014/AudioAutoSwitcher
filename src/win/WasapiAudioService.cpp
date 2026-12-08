#include "win/WasapiAudioService.h"

#include <windows.h>
#include <mmdeviceapi.h>
#include <initguid.h>
#include <functiondiscoverykeys_devpkey.h>

DEFINE_GUID(CLSID_MMDeviceEnumerator, 0xBCDE0395, 0xE52F, 0x467C, 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E);
DEFINE_GUID(IID_IMMDeviceEnumerator, 0xA95664D2, 0x9614, 0x4F35, 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6);
DEFINE_GUID(CLSID_PolicyConfigClient, 0x870af99c, 0x171d, 0x4f9e, 0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9);
DEFINE_GUID(IID_IPolicyConfig, 0xf8679f50, 0x850a, 0x41cf, 0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8);

namespace {

// Interfaccia COM non documentata che Windows usa per cambiare il dispositivo predefinito.
struct IPolicyConfig : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, void**) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, void**) = 0;
  virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, void*, void*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, INT64*, INT64*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, INT64*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, void*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, void*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, void*, void*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, void*, void*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR, ERole) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, INT) = 0;
};

EDataFlow ToWin(aas::Flow f) { return f == aas::Flow::Render ? eRender : eCapture; }

IMMDeviceEnumerator* CreateEnumerator() {
  IMMDeviceEnumerator* e = nullptr;
  return SUCCEEDED(CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL, IID_IMMDeviceEnumerator, reinterpret_cast<void**>(&e))) ? e : nullptr;
}

}  // namespace

namespace aas::win {

std::vector<AudioDevice> WasapiAudioService::Devices(Flow flow) {
  std::vector<AudioDevice> result;
  IMMDeviceEnumerator* e = CreateEnumerator();
  if (!e) return result;
  IMMDeviceCollection* c = nullptr;
  UINT n = 0;
  if (SUCCEEDED(e->EnumAudioEndpoints(ToWin(flow), DEVICE_STATE_ACTIVE, &c))) {
    c->GetCount(&n);
    for (UINT i = 0; i < n; i++) {
      IMMDevice* d = nullptr;
      if (FAILED(c->Item(i, &d))) continue;
      LPWSTR id = nullptr;
      d->GetId(&id);
      IPropertyStore* props = nullptr;
      if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &props))) {
        PROPVARIANT v;
        PropVariantInit(&v);
        if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &v)) && v.vt == VT_LPWSTR && id) result.push_back({id, v.pwszVal});
        PropVariantClear(&v);
        props->Release();
      }
      if (id) CoTaskMemFree(id);
      d->Release();
    }
    c->Release();
  }
  e->Release();
  return result;
}

String WasapiAudioService::DefaultId(Flow flow) {
  String result;
  IMMDeviceEnumerator* e = CreateEnumerator();
  if (!e) return result;
  IMMDevice* d = nullptr;
  if (SUCCEEDED(e->GetDefaultAudioEndpoint(ToWin(flow), eConsole, &d))) {
    LPWSTR id = nullptr;
    if (SUCCEEDED(d->GetId(&id)) && id) { result = id; CoTaskMemFree(id); }
    d->Release();
  }
  e->Release();
  return result;
}

bool WasapiAudioService::SetDefault(const String& deviceId) {
  IPolicyConfig* pc = nullptr;
  if (FAILED(CoCreateInstance(CLSID_PolicyConfigClient, nullptr, CLSCTX_ALL, IID_IPolicyConfig, reinterpret_cast<void**>(&pc)))) return false;
  bool ok = true;
  for (int role = 0; role < 3; role++) if (FAILED(pc->SetDefaultEndpoint(deviceId.c_str(), static_cast<ERole>(role)))) ok = false;
  pc->Release();
  return ok;
}

}  // namespace aas::win
