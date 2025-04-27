#ifndef _HANDLER_
#define _HANDLER_

#include <Windows.h>

#include "CommonApiDecl.h"

class COMMON_API Handler
{
public:
  Handler();
  Handler(const HANDLE handle);
  virtual ~Handler();
  HANDLE get();
  HANDLE *operator&();
  HANDLE operator->();

private:
  // コピー防止
  Handler(const Handler &) = delete;
  Handler &operator=(const Handler &) = delete;

  HANDLE m_handle;
  virtual void release();
};

#endif // _HANDLER_
