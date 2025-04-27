#include <Windows.h>

#include <new>
#include <Shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

#include "DffShxFactory.h"
#include "DffShx.h"


// Reference count of this DLL.
extern UINT g_refCount;

DffShxFactory::DffShxFactory() : m_cRef(1)
{
  InterlockedIncrement(&g_refCount);
}

DffShxFactory::~DffShxFactory()
{
  InterlockedDecrement(&g_refCount);
}

IFACEMETHODIMP DffShxFactory::QueryInterface(REFIID riid, void **ppv)
{
  static const QITAB qit[] =
    {
      QITABENT(DffShxFactory, IClassFactory),
      { 0 },
    };
  return QISearch(this, qit, riid, ppv);
}

IFACEMETHODIMP_(ULONG) DffShxFactory::AddRef()
{
  return InterlockedIncrement(&m_cRef);
}

IFACEMETHODIMP_(ULONG) DffShxFactory::Release()
{
  ULONG cRef = InterlockedDecrement(&m_cRef);
  if (0 == cRef)
    {
      delete this;
    }
  return cRef;
}

IFACEMETHODIMP DffShxFactory::CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv)
{
  HRESULT hr = CLASS_E_NOAGGREGATION;

  // pUnkOuter is used for aggregation. We do not support it in the sample.
  if (pUnkOuter == NULL)
    {
      hr = E_OUTOFMEMORY;

      // Create the COM component.
      DffShx *pExt = new (std::nothrow) DffShx();
      if (pExt)
        {
          // Query the specified interface.
          hr = pExt->QueryInterface(riid, ppv);
          pExt->Release();
        }
    }

  return hr;
}

IFACEMETHODIMP DffShxFactory::LockServer(BOOL fLock)
{
  if (fLock)
    {
      InterlockedIncrement(&g_refCount);
    }
  else
    {
      InterlockedDecrement(&g_refCount);
    }
  return S_OK;
}
