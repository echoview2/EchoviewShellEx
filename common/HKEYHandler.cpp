#include <Windows.h>
#include "HKEYHandler.h"

HKEYHandler::HKEYHandler()
  :m_hkey(NULL)
{
  // DO NOTHING
}

HKEYHandler::~HKEYHandler()
{
  if (m_hkey != NULL)
    {
      ::RegCloseKey(m_hkey);
    }
}

HKEY HKEYHandler::get()
{
  return m_hkey;
}

HKEY *HKEYHandler::getPtr()
{
  return &m_hkey;
}
