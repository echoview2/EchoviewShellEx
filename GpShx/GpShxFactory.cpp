#include <Windows.h>

#include <new>
#include <Shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

#include "GpShxFactory.h"
#include "GpShx.h"


// Reference count of this DLL.
extern UINT g_refCount;

GpShxFactory::GpShxFactory() : m_cRef(1)
{
  InterlockedIncrement(&g_refCount);
}

GpShxFactory::~GpShxFactory()
{
  InterlockedDecrement(&g_refCount);
}

IFACEMETHODIMP GpShxFactory::QueryInterface(REFIID riid, void **ppv)
{
  static const QITAB qit[] =
    {
      QITABENT(GpShxFactory, IClassFactory),
      { 0 },
    };
  return QISearch(this, qit, riid, ppv);
}

IFACEMETHODIMP_(ULONG) GpShxFactory::AddRef()
{
  return InterlockedIncrement(&m_cRef);
}

IFACEMETHODIMP_(ULONG) GpShxFactory::Release()
{
  ULONG cRef = InterlockedDecrement(&m_cRef);
  if (0 == cRef)
    {
      delete this;
    }
  return cRef;
}

IFACEMETHODIMP GpShxFactory::CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv)
{
  HRESULT hr = CLASS_E_NOAGGREGATION;

  // pUnkOuter is used for aggregation. We do not support it in the sample.
  if (pUnkOuter == NULL)
    {
      hr = E_OUTOFMEMORY;

      // Create the COM component.
      GpShx *pExt = new (std::nothrow) GpShx();
      if (pExt)
        {
          // Query the specified interface.
          hr = pExt->QueryInterface(riid, ppv);
          pExt->Release();
        }
    }

  return hr;
}

IFACEMETHODIMP GpShxFactory::LockServer(BOOL fLock)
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
