#ifndef _HKEY_HANDLER_
#define _HKEY_HANDLER_

#include "CommonApiDecl.h"

class COMMON_API HKEYHandler
{
public:
  HKEYHandler();
  ~HKEYHandler();

  HKEY get();
  HKEY *getPtr();

private:
  // コピー防止
  HKEYHandler(const HKEYHandler &) = delete;
  HKEYHandler &operator=(const HKEYHandler &) = delete;

  HKEY m_hkey;
};

#endif // _HKEY_HANDLER_
