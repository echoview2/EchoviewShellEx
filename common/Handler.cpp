#include "Handler.h"

Handler::Handler():m_handle(NULL) {};
Handler::Handler(const HANDLE handle):m_handle(handle) {};
Handler::~Handler() { release(); };
HANDLE Handler::get() { return m_handle; };
HANDLE *Handler::operator&() { return &m_handle; };
HANDLE Handler::operator->() { return m_handle; };

void Handler::release()
{
  if (m_handle != NULL)
    {
      ::CloseHandle(m_handle);
    }
}

