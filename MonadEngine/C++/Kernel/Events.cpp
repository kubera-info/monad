// ##########################################################################
// ### Copyright © 2016–2026 by Wlodzimierz O. Kubera. All rights reserved. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "Events.h"

// STD
#include <deque>
#include <vector>
#include <ranges>

namespace Monad::Kernel
{
    namespace
    {
        /// <summary>
        /// Function signature used to execute an event callback.
        /// </summary>
        using FnExecuteEvent = bool (*)(void* const object);

        /// <summary>
        /// Container storing objects subscribed to a specific event.
        /// </summary>
        struct DequeSkilledObjects final : std::deque<void*>
        {
            explicit DequeSkilledObjects(FnExecuteEvent functor) noexcept;

            /// <summary>
            /// Executes callbacks for all registered objects.
            /// </summary>
            void ForEachFunctor();

            /// <summary>
            /// Executes callbacks on a copy of the container.
            /// Safe when callbacks may unregister themselves.
            /// </summary>
            void ForEachFunctorOnCopy();

        private:
            FnExecuteEvent m_functor;
        };

        /// <summary>
        /// Registry holding all event handlers grouped by event type.
        /// </summary>
        struct ArraySkillCollector
            : std::array<DequeSkilledObjects,
                         static_cast<size_t>(EVENT_IDS::EVENT_ID_SIZE)>
        {
            ArraySkillCollector() noexcept;
        };

        void DequeSkilledObjects::ForEachFunctorOnCopy()
        {
            // Copy is required because callbacks may unregister themselves
            for (auto const& object : std::vector<void*>{cbegin(), cend()})
                m_functor(object);
        }

        ArraySkillCollector g_registry;
    } // namespace

    // ---------------------------------------------------------------------

    void RegisterEventGeneric(
        EVENT_IDS const event,
        void* const object)
    {
        g_registry
            [static_cast<size_t>(event)]
                .emplace_back(object);
    }

    void UnregisterEventGeneric(
        DequeSkilledObjects& objects,
        void* const object)
    {
        if (auto const it = std::ranges::find(objects, object);
            it != objects.cend())
            objects.erase(it);
    }

    bool IsRegisteredEvent(
        EVENT_IDS const event,
        void const* managerStub)
    {
        auto const& container =
            g_registry[static_cast<size_t>(event)];

        return container.cend() != std::ranges::find(container, managerStub);
    }

    void* RegisteredEventIterator(
        EVENT_IDS const event,
        void const* managerStub)
    {
        auto& container =
            g_registry[static_cast<size_t>(event)];

        auto itFind = std::ranges::find(container, managerStub);
        if (container.cend() != itFind)
            if (managerStub == *itFind)
                return &(*itFind);

        return nullptr;
    }

    void FireEvent(
        EVENT_IDS const event)
    {
        g_registry
            [static_cast<size_t>(event)]
                .ForEachFunctor();
    }

    void FireEventOnCopy(
        EVENT_IDS const event)
    {
        g_registry
            [static_cast<size_t>(event)]
                .ForEachFunctorOnCopy();
    }

    void FireEventFont()
    {
        FireEvent(EVENT_IDS::LANGUAGE_CHANGE_FONT);
        FireEvent(EVENT_IDS::LANGUAGE_CHANGE_EMOJI);
    }

    void RegisterEvent(
        EVENT_IDS const event,
        void* managerStub)
    {
        if (!IsRegisteredEvent(event, managerStub))
            RegisterEventGeneric(event, managerStub);
    }

    void UnregisterEvent(
        EVENT_IDS event,
        void* managerStub)
    {
        UnregisterEventGeneric(
            g_registry[static_cast<size_t>(event)],
            managerStub);
    }

    void ReplaceEvent(
        EVENT_IDS event,
        void* soourcePtrManagerStub,
        void* destinateManagerStub)
    {
        if (auto ptr = RegisteredEventIterator(event, soourcePtrManagerStub); ptr)
            *static_cast<void**>(ptr) = destinateManagerStub;
    }
    // ---------------------------------------------------------------------

    ArraySkillCollector::ArraySkillCollector() noexcept
        : array{
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventFrameMoveStub*>(o)->OnFrameMoveStub(); }},
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventPointerDownStub*>(o)->OnPointerDownStub(); }},
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventPointerUpStub*>(o)->OnPointerUpStub(); }},
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventD3DCreateStub*>(o)->OnD3DCreateStub(); }},
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventD3DRenderStub*>(o)->OnD3DRenderStub(); }},
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventClearD3DAssetsStub*>(o)->OnClearD3DAssetsStub(); }},
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventLanguageChangeEmojiStub*>(o)->OnLanguageChangeEmojiStub(); }},
              DequeSkilledObjects{[](void* o) noexcept
                                  { return static_cast<EventLanguageChangeFontStub*>(o)->OnLanguageChangeFontStub(); }}}
    {}

    DequeSkilledObjects::DequeSkilledObjects(
        FnExecuteEvent functor) noexcept
        : m_functor(functor)
    {
        assert(m_functor != nullptr);
    }

    void DequeSkilledObjects::ForEachFunctor()
    {
        for (auto const& object : *this)
            if (!m_functor(object))
                break;
    }
} // namespace Monad::Kernel
