/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#ifndef XEUS_DAP_EVENT_MANAGER_ZMQ_HPP
#define XEUS_DAP_EVENT_MANAGER_ZMQ_HPP

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <utility>

#include "xeus/xeus_context.hpp"
#include "xeus/xdap_event_manager.hpp"
#include "xeus/xkernel_configuration.hpp"

#include "xeus-zmq.hpp"

namespace nl = nlohmann;

namespace xeus
{
    class xdap_event_publisher;

    class XEUS_ZMQ_API xdap_event_manager_zmq : public xdap_event_manager
    {
    public:

        xdap_event_manager_zmq(
            xcontext& context,
            const xkernel_configuration& config,
            std::string user_name,
            std::string session_id
        );

        ~xdap_event_manager_zmq();

        void start_event_poller();
        void run_event_poller();
        void stop_event_poller();
        void reset();

    private:

        void post_event_impl(nl::json event, nl::json parent_header) override;
        void publish_event(nl::json message, nl::json parent_header) override;

        using message_queue_t = std::queue<std::pair<nl::json, nl::json>>;
        message_queue_t m_message_queue;
        std::mutex m_queue_mutex;
        std::condition_variable m_queue_cv;

        std::unique_ptr<xdap_event_publisher> p_publisher;
        std::atomic<bool> m_running;
    };
}

#endif

