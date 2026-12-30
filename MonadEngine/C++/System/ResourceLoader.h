// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Monad
#include "Threads/ThreadPool.h"
#include "Kernel/BytesVector.h"

namespace Monad::System
{
    Kernel::SpanBytes ExtractResourceToMemory(int resourceId, LPCTSTR resourceType);

    struct TaskSaverProfileIco : Threads::ThreadPool::ITask
    {
        TaskSaverProfileIco();
        void Run() final;
    };
} // namespace Monad::System