#ifndef _ICON_TOOLS_
#define _ICON_TOOLS_

#include "CommonApiDecl.h"

class COMMON_API IconTools
{
public:
  static HRESULT AddIconToMenuItem(HMENU hmenu,
                                   int iMenuItem,
                                   BOOL fByPosition,
                                   HICON hicon,
                                   BOOL fAutoDestroy,
                                   __out_opt HBITMAP *phbmp);

private:
  // インスタンス生成禁止
  IconTools() = delete;

  // コピー禁止
  IconTools(const IconTools &) = delete;
  IconTools &operator=(const IconTools &) = delete;
};
#endif // _ICON_TOOLS_
