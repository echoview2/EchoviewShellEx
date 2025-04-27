#pragma once

#include <unknwn.h>     // For IClassFactory
#include <windows.h>

class UpdateShxFactory : public IClassFactory
{
public:
  UpdateShxFactory();

  // IUnknown
  IFACEMETHODIMP QueryInterface(REFIID riid, void **ppv);
  IFACEMETHODIMP_(ULONG) AddRef();
  IFACEMETHODIMP_(ULONG) Release();

  // IUpdateShxFactory
  IFACEMETHODIMP CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv);
  IFACEMETHODIMP LockServer(BOOL fLock);

protected:
  ~UpdateShxFactory();

private:
  long m_cRef;
};
