#pragma once

#include <cstdlib>
#include <cmsis_os2.h>

namespace fmtlog
{
    class CmsisMutex
    {
    public:
        CmsisMutex()
        {
            osMutexAttr_t attributes = {};
            attributes.attr_bits = osMutexPrioInherit;
            _handle = osMutexNew(&attributes);
            if (_handle == nullptr)
            {
                std::abort();
            }
        }

        ~CmsisMutex()
        {
            if (osMutexDelete(_handle) != osOK)
            {
                std::abort();
            }
        }

        CmsisMutex(const CmsisMutex &) = delete;
        CmsisMutex &operator=(const CmsisMutex &) = delete;

        void lock() noexcept
        {
            if (osMutexAcquire(_handle, osWaitForever) != osOK)
            {
                std::abort();
            }
        }

        void unlock() noexcept
        {
            if (osMutexRelease(_handle) != osOK)
            {
                std::abort();
            }
        }

    private:
        osMutexId_t _handle;
    };
}
