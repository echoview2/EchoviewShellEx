#include <Windows.h>

#include <new>
#include <Shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

#include "UpdateShxFactory.h"
#include "UpdateShx.h"


// Reference count of this DLL.
extern UINT g_refCount;

UpdateShxFactory::UpdateShxFactory() : m_cRef(1)
{
  InterlockedIncrement(&g_refCount);
}

UpdateShxFactory::~UpdateShxFactory()
{
  InterlockedDecrement(&g_refCount);
}

IFACEMETHODIMP UpdateShxFactory::QueryInterface(REFIID riid, void **ppv)
{
  static const QITAB qit[] =
    {
      QITABENT(UpdateShxFactory, IClassFactory),
      { 0 },
    };
  return QISearch(this, qit, riid, ppv);
}

IFACEMETHODIMP_(ULONG) UpdateShxFactory::AddRef()
{
  return InterlockedIncrement(&m_cRef);
}

IFACEMETHODIMP_(ULONG) UpdateShxFactory::Release()
{
  ULONG cRef = InterlockedDecrement(&m_cRef);
  if (0 == cRef)
    {
      delete this;
    }
  return cRef;
}

IFACEMETHODIMP UpdateShxFactory::CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv)
{
  HRESULT hr = CLASS_E_NOAGGREGATION;

  // pUnkOuter is used for aggregation. We do not support it in the sample.
  if (pUnkOuter == NULL)
    {
      hr = E_OUTOFMEMORY;

      // Create the COM component.
      UpdateShx *pExt = new (std::nothrow) UpdateShx();
      if (pExt)
        {
          // Query the specified interface.
          hr = pExt->QueryInterface(riid, ppv);
          pExt->Release();
        }
    }

  return hr;
}

IFACEMETHODIMP UpdateShxFactory::LockServer(BOOL fLock)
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
