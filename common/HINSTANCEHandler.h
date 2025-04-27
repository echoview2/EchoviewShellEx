#ifndef _HINSTANCE_HANDLER_
#define _HINSTANCE_HANDLER_

#include <Windows.h>

#include "CommonApiDecl.h"

class COMMON_API HINSTANCEHandler
{
public:
  HINSTANCEHandler();
  HINSTANCEHandler(const HINSTANCE hInstance);
  virtual ~HINSTANCEHandler();
  HINSTANCE get();
  HINSTANCE *operator&();
  HINSTANCE operator->();

private:
  // コピー防止
  HINSTANCEHandler(const HINSTANCEHandler &) = delete;
  HINSTANCEHandler &operator=(const HINSTANCEHandler &) = delete;

  HINSTANCE m_hInstance;
  virtual void release();
};

#endif // _HINSTANCE_HANDLER_
