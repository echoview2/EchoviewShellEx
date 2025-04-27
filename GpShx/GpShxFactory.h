#pragma once

#include <unknwn.h>     // For IClassFactory
#include <windows.h>

class GpShxFactory : public IClassFactory
{
public:
  GpShxFactory();

  // IUnknown
  IFACEMETHODIMP QueryInterface(REFIID riid, void **ppv);
  IFACEMETHODIMP_(ULONG) AddRef();
  IFACEMETHODIMP_(ULONG) Release();

  // IUpdateShxFactory
  IFACEMETHODIMP CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv);
  IFACEMETHODIMP LockServer(BOOL fLock);

protected:
  ~GpShxFactory();

private:
  long m_cRef;
};
