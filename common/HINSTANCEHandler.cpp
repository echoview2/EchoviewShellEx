#include "HINSTANCEHandler.h"

HINSTANCEHandler::HINSTANCEHandler():m_hInstance(NULL) {};
HINSTANCEHandler::HINSTANCEHandler(const HINSTANCE hInstance):m_hInstance(hInstance) {};
HINSTANCEHandler::~HINSTANCEHandler() { release(); };
HINSTANCE HINSTANCEHandler::get() { return m_hInstance; };
HINSTANCE *HINSTANCEHandler::operator&() { return &m_hInstance; };
HINSTANCE HINSTANCEHandler::operator->() { return m_hInstance; };

void HINSTANCEHandler::release()
{
  if (m_hInstance != 0)
    {
      ::FreeLibrary(m_hInstance);
    }
}
